import Clutter from 'gi://Clutter';
import Gio from 'gi://Gio';
import GLib from 'gi://GLib';
import {Extension} from 'resource:///org/gnome/shell/extensions/extension.js';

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

    _sendShortcut(keyval) {
        if (!this._vkbd)
            return;
        const shift = this._isTerminal();
        const us = () => GLib.get_monotonic_time();
        // Ensure Super is released before injecting Ctrl+(Shift)+C/V
        this._vkbd.notify_keyval(us(), Clutter.KEY_Super_L, Clutter.KeyState.RELEASED);
        this._vkbd.notify_keyval(us(), Clutter.KEY_Super_R, Clutter.KeyState.RELEASED);
        this._vkbd.notify_keyval(us(), Clutter.KEY_Control_L, Clutter.KeyState.PRESSED);
        if (shift)
            this._vkbd.notify_keyval(us(), Clutter.KEY_Shift_L, Clutter.KeyState.PRESSED);
        this._vkbd.notify_keyval(us(), keyval, Clutter.KeyState.PRESSED);
        this._vkbd.notify_keyval(us(), keyval, Clutter.KeyState.RELEASED);
        if (shift)
            this._vkbd.notify_keyval(us(), Clutter.KEY_Shift_L, Clutter.KeyState.RELEASED);
        this._vkbd.notify_keyval(us(), Clutter.KEY_Control_L, Clutter.KeyState.RELEASED);
    }

    Copy() {
        this._sendShortcut(Clutter.KEY_c);
    }

    Paste() {
        this._sendShortcut(Clutter.KEY_v);
    }
}
