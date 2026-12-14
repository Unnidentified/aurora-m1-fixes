import Clutter from 'gi://Clutter';
import Gio from 'gi://Gio';
import GLib from 'gi://GLib';
import GObject from 'gi://GObject';
import Shell from 'gi://Shell';
import {Extension, InjectionManager} from 'resource:///org/gnome/shell/extensions/extension.js';
import * as Main from 'resource:///org/gnome/shell/ui/main.js';
import * as SwipeTracker from 'resource:///org/gnome/shell/ui/swipeTracker.js';
import * as WorkspaceAnimation from 'resource:///org/gnome/shell/ui/workspaceAnimation.js';

const MUTTER_BUS = 'org.gnome.Mutter.DisplayConfig';
const MUTTER_PATH = '/org/gnome/Mutter/DisplayConfig';
const ZERO_EPSILON = 0.001;

export default class AuroraPanelTweaksExtension extends Extension {
    enable() {
        this._ppIndicator = null;
        this._ppVisibleId = 0;
        this._idleInitId = 0;
        this._bmChangedId = 0;
        this._scaleObj = null;
        this._scaleValueId = 0;
        this._powerSaveDelayId = 0;
        this._powerSaveGuardId = 0;
        this._offByUs = false;
        this._datePad = null;
        this._datePadVisibleId = 0;
        this._datePadConstraints = [];
        this._wacSwipeTracker = null;
        this._wacTrackerNotifyId = 0;
        this._wsSwipeTracker = null;
        this._wsSwipeIds = [];
        this._wsModBinding = null;
        this._swipeStartIdx = 0;
        this._swipeTriggered = false;
        this._inj = new InjectionManager();

        this._disableWorkspaceSwitchAnimation();
        this._disableLinshotAnimation();
        this._hideDateMenuIndicatorPad();
        this._hookPowerProfiles();
        this._hookBrightness();
        if (!this._ppIndicator) {
            this._idleInitId = GLib.idle_add(GLib.PRIORITY_DEFAULT, () => {
                this._idleInitId = 0;
                this._hideDateMenuIndicatorPad();
                this._hookPowerProfiles();
                return GLib.SOURCE_REMOVE;
            });
        }
    }

    disable() {
        for (const [obj, id] of this._wsSwipeIds) {
            if (obj && id) {
                try {
                    obj.disconnect(id);
                } catch (_e) {
                    // Already disconnected.
                }
            }
        }
        this._wsSwipeIds = [];
        if (this._wsModBinding) {
            this._wsModBinding.unbind();
            this._wsModBinding = null;
        }
        if (this._wsSwipeTracker) {
            this._wsSwipeTracker.destroy();
            this._wsSwipeTracker = null;
        }
        if (this._wacTrackerNotifyId && this._wacSwipeTracker) {
            try {
                this._wacSwipeTracker.disconnect(this._wacTrackerNotifyId);
            } catch (_e) {
                // Already disconnected.
            }
        }
        this._wacTrackerNotifyId = 0;
        if (this._wacSwipeTracker) {
            this._wacSwipeTracker.enabled = !Main.overview.visible;
            this._wacSwipeTracker = null;
        }
        if (this._inj) {
            this._inj.clear();
            this._inj = null;
        }
        if (this._idleInitId) {
            GLib.source_remove(this._idleInitId);
            this._idleInitId = 0;
        }
        if (this._powerSaveDelayId) {
            GLib.source_remove(this._powerSaveDelayId);
            this._powerSaveDelayId = 0;
        }
        if (this._powerSaveGuardId) {
            GLib.source_remove(this._powerSaveGuardId);
            this._powerSaveGuardId = 0;
        }
        if (this._ppVisibleId && this._ppIndicator) {
            try {
                this._ppIndicator.disconnect(this._ppVisibleId);
            } catch (_e) {
                // Already disconnected.
            }
        }
        this._ppVisibleId = 0;
        if (this._ppIndicator) {
            const toggle = Main.panel.statusArea.quickSettings?._powerProfiles?._powerProfilesToggle;
            if (toggle)
                this._ppIndicator.visible = toggle.checked;
            this._ppIndicator = null;
        }
        if (this._scaleValueId && this._scaleObj) {
            try {
                this._scaleObj.disconnect(this._scaleValueId);
            } catch (_e) {
                // Already disconnected.
            }
        }
        this._scaleValueId = 0;
        this._scaleObj = null;
        if (this._bmChangedId && Main.brightnessManager) {
            try {
                Main.brightnessManager.disconnect(this._bmChangedId);
            } catch (_e) {
                // Already disconnected.
            }
        }
        this._bmChangedId = 0;
        if (this._offByUs) {
            this._setPowerSaveMode(0);
            this._offByUs = false;
        }
        if (this._datePadVisibleId && this._datePad) {
            try {
                this._datePad.disconnect(this._datePadVisibleId);
            } catch (_e) {
                // Already disconnected.
            }
        }
        this._datePadVisibleId = 0;
        for (const constraint of this._datePadConstraints) {
            try {
                constraint.enabled = true;
            } catch (_e) {
                // Already disposed.
            }
        }
        this._datePadConstraints = [];
        if (this._datePad) {
            const ind = Main.panel.statusArea.dateMenu?._indicator;
            if (ind)
                this._datePad.visible = ind.visible;
            this._datePad = null;
        }
    }

    _hideDateMenuIndicatorPad() {
        if (this._datePad)
            return;
        const dm = Main.panel.statusArea.dateMenu;
        const box = dm?._clockDisplay?.get_parent();
        if (!box)
            return;
        const pad = box.get_child_at_index(0);
        if (!pad || pad === dm._clockDisplay || pad === dm._indicator)
            return;
        this._datePad = pad;
        const constraints = pad.get_constraints?.() || [];
        for (const constraint of constraints) {
            constraint.enabled = false;
            this._datePadConstraints.push(constraint);
        }
        pad.set_width(0);
        pad.visible = false;
        this._datePadVisibleId = pad.connect('notify::visible', () => {
            if (pad.visible)
                pad.visible = false;
        });
    }

    _disableWorkspaceSwitchAnimation() {
        // Cancel any in-flight keyboard/panel switch immediately and bypass the 250ms ease.
        this._inj.overrideMethod(
            WorkspaceAnimation.WorkspaceAnimationController.prototype,
            'animateSwitch',
            () => function (_from, _to, _direction, onComplete) {
                onComplete();
            }
        );

        // WorkspaceAnimationController binds its _swipeTracker callbacks in its constructor
        // before extensions load, so disable GNOME's built-in swipe tracker (which creates
        // cloned MonitorGroups and slides them with black gaps) and keep it disabled across
        // overview open/close transitions.
        const wac = Main.wm._workspaceAnimation;
        if (wac?._swipeTracker) {
            this._wacSwipeTracker = wac._swipeTracker;
            this._wacSwipeTracker.enabled = false;
            this._wacTrackerNotifyId = this._wacSwipeTracker.connect('notify::enabled', st => {
                if (st.enabled)
                    st.enabled = false;
            });
        }

        // Replace with a lightweight horizontal/vertical SwipeTracker that switches
        // workspaces instantaneously without building MonitorGroups or animating.
        const tracker = new SwipeTracker.SwipeTracker(
            global.stage,
            Clutter.Orientation.HORIZONTAL,
            Shell.ActionMode.NORMAL,
            {
                allowDrag: false,
                phase: Clutter.EventPhase.CAPTURE,
                name: 'Aurora instant workspace swipe',
            }
        );
        this._wsSwipeTracker = tracker;
        this._wsModBinding = global.display.bind_property(
            'compositor-modifiers',
            tracker,
            'scroll-modifiers',
            GObject.BindingFlags.SYNC_CREATE
        );
        this._wsSwipeIds.push([
            Main.overview,
            Main.overview.connect('showing', () => {
                if (this._wsSwipeTracker)
                    this._wsSwipeTracker.enabled = false;
            }),
        ]);
        this._wsSwipeIds.push([
            Main.overview,
            Main.overview.connect('hiding', () => {
                if (this._wsSwipeTracker)
                    this._wsSwipeTracker.enabled = true;
            }),
        ]);
        this._wsSwipeIds.push([
            tracker,
            tracker.connect('begin', t => {
                const wm = global.workspace_manager;
                t.orientation = wm.layout_rows !== -1
                    ? Clutter.Orientation.HORIZONTAL
                    : Clutter.Orientation.VERTICAL;
                const n = wm.get_n_workspaces();
                const active = wm.get_active_workspace_index();
                this._swipeStartIdx = active;
                this._swipeTriggered = false;
                t.confirmSwipe(400, [...Array(n).keys()], active, active);
            }),
        ]);
        this._wsSwipeIds.push([
            tracker,
            tracker.connect('update', (_t, progress) => {
                if (this._swipeTriggered)
                    return;
                const delta = progress - this._swipeStartIdx;
                if (Math.abs(delta) < 0.22)
                    return;
                const wm = global.workspace_manager;
                const target = Math.max(0, Math.min(wm.get_n_workspaces() - 1, this._swipeStartIdx + (delta > 0 ? 1 : -1)));
                if (target !== this._swipeStartIdx) {
                    this._swipeTriggered = true;
                    wm.get_workspace_by_index(target)?.activate(global.get_current_time());
                }
            }),
        ]);
        this._wsSwipeIds.push([
            tracker,
            tracker.connect('end', (_t, _duration, endProgress) => {
                if (!this._swipeTriggered) {
                    const wm = global.workspace_manager;
                    const target = Math.round(endProgress);
                    if (target !== this._swipeStartIdx && target >= 0 && target < wm.get_n_workspaces())
                        wm.get_workspace_by_index(target)?.activate(global.get_current_time());
                }
                this._swipeTriggered = false;
            }),
        ]);
    }

    _disableLinshotAnimation() {
        const wmProto = Object.getPrototypeOf(Main.wm);
        this._inj.overrideMethod(
            wmProto,
            '_shouldAnimateActor',
            original => function (actor, types) {
                const win = actor?.meta_window;
                if (win) {
                    const wm = (win.get_wm_class() || '').toLowerCase();
                    const title = (win.get_title() || '').toLowerCase();
                    if (wm === 'linshot' || title.startsWith('linshot'))
                        return false;
                }
                return original.call(this, actor, types);
            }
        );
    }

    _hookPowerProfiles() {
        const indicator = Main.panel.statusArea.quickSettings?._powerProfiles?._indicator;
        if (!indicator || this._ppIndicator === indicator)
            return;
        this._ppIndicator = indicator;
        indicator.visible = false;
        this._ppVisibleId = indicator.connect('notify::visible', () => {
            if (indicator.visible)
                indicator.visible = false;
        });
    }

    _hookBrightness() {
        const bm = Main.brightnessManager;
        if (!bm)
            return;
        this._attachScale(bm.globalScale);
        this._bmChangedId = bm.connect('changed', () => {
            this._attachScale(bm.globalScale);
        });
    }

    _attachScale(scale) {
        if (this._scaleObj === scale)
            return;
        if (this._scaleValueId && this._scaleObj) {
            try {
                this._scaleObj.disconnect(this._scaleValueId);
            } catch (_e) {
                // Already disconnected.
            }
        }
        this._scaleValueId = 0;
        this._scaleObj = scale;
        if (!scale)
            return;
        this._scaleValueId = scale.connect('notify::value', () => this._onBrightnessChanged());
        this._onBrightnessChanged();
    }

    _setPowerSaveMode(mode) {
        Gio.DBus.session.call(
            MUTTER_BUS,
            MUTTER_PATH,
            'org.freedesktop.DBus.Properties',
            'Set',
            new GLib.Variant('(ssv)', [
                MUTTER_BUS,
                'PowerSaveMode',
                new GLib.Variant('i', mode),
            ]),
            null,
            Gio.DBusCallFlags.NONE,
            -1,
            null,
            null
        );
    }

    _ensureZeroPowerSave() {
        if (!this._scaleObj || this._scaleObj.value > ZERO_EPSILON)
            return;
        if (Main.screenShield?.locked)
            return;
        this._setPowerSaveMode(1);
        this._offByUs = true;
    }

    _onBrightnessChanged() {
        if (!this._scaleObj)
            return;
        if (this._scaleObj.value <= ZERO_EPSILON) {
            if (!this._powerSaveDelayId) {
                this._powerSaveDelayId = GLib.timeout_add(GLib.PRIORITY_DEFAULT, 120, () => {
                    this._powerSaveDelayId = 0;
                    this._ensureZeroPowerSave();
                    return GLib.SOURCE_REMOVE;
                });
            }
            if (!this._powerSaveGuardId) {
                this._powerSaveGuardId = GLib.timeout_add(GLib.PRIORITY_DEFAULT, 400, () => {
                    if (!this._scaleObj || this._scaleObj.value > ZERO_EPSILON) {
                        this._powerSaveGuardId = 0;
                        return GLib.SOURCE_REMOVE;
                    }
                    this._ensureZeroPowerSave();
                    return GLib.SOURCE_CONTINUE;
                });
            }
        } else {
            if (this._powerSaveDelayId) {
                GLib.source_remove(this._powerSaveDelayId);
                this._powerSaveDelayId = 0;
            }
            if (this._powerSaveGuardId) {
                GLib.source_remove(this._powerSaveGuardId);
                this._powerSaveGuardId = 0;
            }
            if (this._offByUs) {
                this._setPowerSaveMode(0);
                this._offByUs = false;
            }
        }
    }
}
