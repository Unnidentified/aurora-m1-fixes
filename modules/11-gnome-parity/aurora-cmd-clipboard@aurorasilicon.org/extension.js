import Clutter from 'gi://Clutter';
import Gio from 'gi://Gio';
import GLib from 'gi://GLib';
import Meta from 'gi://Meta';
import Shell from 'gi://Shell';
import {Extension} from 'resource:///org/gnome/shell/extensions/extension.js';
import * as Main from 'resource:///org/gnome/shell/ui/main.js';

const IFACE_XML = `
<node>
  <interface name="org.aurora.CmdClipboard">
    <method name="Copy"/>
    <method name="Paste"/>
    <method name="GetFocusedApp">
      <arg type="s" direction="out" name="app"/>
    </method>
  </interface>
</node>`;

// Linux evdev keycodes (ClutterVirtualInputDeviceNative takes evdev codes).
// Use Right Control so synthetic Ctrl+C/V never matches Mutter's Control_L overlay-key.
const KEY_RIGHTCTRL = 97;
const KEY_LEFTSHIFT = 42;
const KEY_C = 46;
const KEY_V = 47;

const PENDING_TTL_US = 3_000_000;
const TRIGGER_HOLD_TIMEOUT_US = 350_000;

const TERMINAL_CLASSES = new Set([
    'ptyxis',
    'org.gnome.ptyxis',
    'alacritty',
    'kitty',
    'foot',
    'org.wezfurlong.wezterm',
    'wezterm',
    'gnome-terminal-server',
    'org.gnome.terminal',
    'konsole',
    'xterm',
]);

export default class AuroraCmdClipboardExtension extends Extension {
    enable() {
        const backend = global.stage.context?.get_backend?.()
            ?? global.stage.get_context?.().get_backend?.();
        const seat = backend.get_default_seat();
        this._vkbd = seat.create_virtual_device(Clutter.InputDeviceType.KEYBOARD_DEVICE);
        this._pending = [];
        this._heldKeys = new Map();
        this._capturedId = 0;
        this._pollId = 0;
        this._idleId = 0;

        this._settings = this.getSettings();
        Main.wm.addKeybinding(
            'copy-shortcut',
            this._settings,
            Meta.KeyBindingFlags.IGNORE_AUTOREPEAT,
            Shell.ActionMode.NORMAL,
            () => this._onHotkey(KEY_C)
        );
        Main.wm.addKeybinding(
            'paste-shortcut',
            this._settings,
            Meta.KeyBindingFlags.NONE,
            Shell.ActionMode.NORMAL,
            () => this._onHotkey(KEY_V)
        );

        this._dbus = Gio.DBusExportedObject.wrapJSObject(IFACE_XML, this);
        this._dbus.export(Gio.DBus.session, '/org/aurora/CmdClipboard');
        this._nameId = Gio.bus_own_name(
            Gio.BusType.SESSION,
            'org.aurora.CmdClipboard',
            Gio.BusNameOwnerFlags.NONE,
            null,
            null,
            null
        );
    }

    disable() {
        this._clearWaiters();
        this._pending = [];
        this._heldKeys.clear();

        Main.wm.removeKeybinding('copy-shortcut');
        Main.wm.removeKeybinding('paste-shortcut');
        this._settings = null;

        if (this._nameId) {
            Gio.bus_unown_name(this._nameId);
            this._nameId = 0;
        }
        if (this._dbus) {
            this._dbus.unexport();
            this._dbus = null;
        }
        this._vkbd = null;
    }

    GetFocusedApp() {
        const win = global.display.focus_window;
        if (!win)
            return '';
        return (win.get_wm_class() || win.get_gtk_application_id() || '').toLowerCase();
    }

    _isTerminal() {
        const win = global.display.focus_window;
        if (!win)
            return false;
        const candidates = [
            win.get_wm_class(),
            win.get_wm_class_instance(),
            win.get_gtk_application_id(),
        ];
        return candidates.some(c => c && TERMINAL_CLASSES.has(c.toLowerCase()));
    }

    _isSuperPressed() {
        const [, , mods] = global.get_pointer();
        return (mods & (Clutter.ModifierType.SUPER_MASK | Clutter.ModifierType.MOD4_MASK)) !== 0;
    }

    _isTriggerHeld(keyCode, now) {
        const until = this._heldKeys.get(keyCode);
        if (until === undefined)
            return false;
        if (until <= now) {
            this._heldKeys.delete(keyCode);
            return false;
        }
        return true;
    }

    _sendShortcut(keyCode) {
        if (!this._vkbd)
            return;
        const shift = this._isTerminal();
        const us = () => GLib.get_monotonic_time();
        this._vkbd.notify_key(us(), KEY_RIGHTCTRL, Clutter.KeyState.PRESSED);
        if (shift)
            this._vkbd.notify_key(us(), KEY_LEFTSHIFT, Clutter.KeyState.PRESSED);
        this._vkbd.notify_key(us(), keyCode, Clutter.KeyState.PRESSED);
        this._vkbd.notify_key(us(), keyCode, Clutter.KeyState.RELEASED);
        if (shift)
            this._vkbd.notify_key(us(), KEY_LEFTSHIFT, Clutter.KeyState.RELEASED);
        this._vkbd.notify_key(us(), KEY_RIGHTCTRL, Clutter.KeyState.RELEASED);
    }

    _clearWaiters() {
        if (this._capturedId) {
            global.stage.disconnect(this._capturedId);
            this._capturedId = 0;
        }
        if (this._pollId) {
            GLib.source_remove(this._pollId);
            this._pollId = 0;
        }
        if (this._idleId) {
            GLib.source_remove(this._idleId);
            this._idleId = 0;
        }
    }

    _flushIfReady() {
        const now = GLib.get_monotonic_time();
        this._pending = this._pending.filter(item => item.expiresAt > now);
        if (this._pending.length === 0) {
            this._clearWaiters();
            return;
        }
        if (this._isSuperPressed())
            return;
        if (this._pending.some(item => this._isTriggerHeld(item.keyCode, now)))
            return;

        const items = this._pending.splice(0, this._pending.length);
        this._clearWaiters();
        for (const item of items)
            this._sendShortcut(item.keyCode);
    }

    _scheduleSend(keyCode) {
        const now = GLib.get_monotonic_time();
        if (!this._isSuperPressed() && !this._isTriggerHeld(keyCode, now)) {
            this._sendShortcut(keyCode);
            return;
        }

        if (this._pending.length >= 5)
            this._pending.shift();
        this._pending.push({
            keyCode,
            expiresAt: now + PENDING_TTL_US,
        });

        if (!this._capturedId) {
            this._capturedId = global.stage.connect('captured-event', (_actor, event) => {
                if (event.type() !== Clutter.EventType.KEY_RELEASE)
                    return Clutter.EVENT_PROPAGATE;
                this._heldKeys.delete(event.get_key_code() - 8);
                if (!this._idleId) {
                    this._idleId = GLib.idle_add(GLib.PRIORITY_DEFAULT, () => {
                        this._idleId = 0;
                        this._flushIfReady();
                        return GLib.SOURCE_REMOVE;
                    });
                }
                return Clutter.EVENT_PROPAGATE;
            });
        }

        if (!this._pollId) {
            this._pollId = GLib.timeout_add(GLib.PRIORITY_DEFAULT, 15, () => {
                this._flushIfReady();
                return this._pending.length > 0 ? GLib.SOURCE_CONTINUE : GLib.SOURCE_REMOVE;
            });
        }
    }

    _onHotkey(keyCode) {
        this._heldKeys.set(keyCode, GLib.get_monotonic_time() + TRIGGER_HOLD_TIMEOUT_US);
        this._scheduleSend(keyCode);
    }

    Copy() {
        this._scheduleSend(KEY_C);
    }

    Paste() {
        this._scheduleSend(KEY_V);
    }
}
