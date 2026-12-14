import Clutter from 'gi://Clutter';
import GObject from 'gi://GObject';
import St from 'gi://St';
import {Extension} from 'resource:///org/gnome/shell/extensions/extension.js';
import * as Main from 'resource:///org/gnome/shell/ui/main.js';
import * as PanelMenu from 'resource:///org/gnome/shell/ui/panelMenu.js';

const WorkspaceSwitcherIndicator = GObject.registerClass(
class WorkspaceSwitcherIndicator extends PanelMenu.Button {
    _init() {
        super._init(0.0, 'Aurora Workspaces', true);
        this.reactive = false;
        this.can_focus = false;
        this.track_hover = false;
        this.add_style_class_name('aurora-workspaces-panel-button');

        this._destroyed = false;
        this._box = new St.BoxLayout({
            style_class: 'aurora-workspaces-box',
            reactive: true,
            y_expand: true,
            y_align: Clutter.ActorAlign.FILL,
        });
        this.add_child(this._box);

        this._wm = global.workspace_manager;
        this._signals = [
            [this._wm, this._wm.connect('notify::n-workspaces', () => this._rebuild())],
            [this._wm, this._wm.connect('notify::active-workspace', () => this._updateStates())],
            [this._wm, this._wm.connect('active-workspace-changed', () => this._updateStates())],
            [this._wm, this._wm.connect('workspace-added', () => this._rebuild())],
            [this._wm, this._wm.connect('workspace-removed', () => this._rebuild())],
            [global.window_manager, global.window_manager.connect('switch-workspace', () => this._updateStates())],
            [global.display, global.display.connect('window-entered-monitor', () => this._updateStates())],
            [global.display, global.display.connect('window-left-monitor', () => this._updateStates())],
        ];
        this._scrollId = this._box.connect('scroll-event', (_actor, event) => {
            if (this._destroyed)
                return Clutter.EVENT_PROPAGATE;
            const dir = event.get_scroll_direction();
            const active = this._wm.get_active_workspace_index();
            const count = this._wm.get_n_workspaces();
            let target = active;
            if (dir === Clutter.ScrollDirection.UP || dir === Clutter.ScrollDirection.LEFT)
                target = Math.max(0, active - 1);
            else if (dir === Clutter.ScrollDirection.DOWN || dir === Clutter.ScrollDirection.RIGHT)
                target = Math.min(count - 1, active + 1);
            if (target !== active) {
                const ws = this._wm.get_workspace_by_index(target);
                ws?.activate(global.get_current_time());
            }
            return Clutter.EVENT_STOP;
        });

        this._buttons = [];
        this._rebuild();
    }

    _rebuild() {
        if (this._destroyed || !this._box)
            return;
        this._box.destroy_all_children();
        this._buttons = [];
        const count = this._wm.get_n_workspaces();
        const addDivider = () => {
            this._box.add_child(new St.Widget({
                style_class: 'aurora-workspace-divider',
                y_expand: true,
                y_align: Clutter.ActorAlign.FILL,
            }));
        };
        addDivider();
        for (let i = 0; i < count; i++) {
            const index = i;
            const btn = new St.Button({
                style_class: 'aurora-workspace-square',
                reactive: true,
                can_focus: true,
                track_hover: true,
                accessible_name: `Workspace ${index + 1}`,
                y_expand: true,
                y_align: Clutter.ActorAlign.FILL,
            });
            btn.connect('clicked', () => {
                if (this._destroyed)
                    return;
                const ws = this._wm.get_workspace_by_index(index);
                ws?.activate(global.get_current_time());
            });
            this._box.add_child(btn);
            this._buttons.push(btn);
            addDivider();
        }
        this._updateStates();
    }

    _updateStates() {
        if (this._destroyed || !this._buttons.length)
            return;
        const active = this._wm.get_active_workspace_index();
        for (let i = 0; i < this._buttons.length; i++) {
            const btn = this._buttons[i];
            if (!btn)
                continue;
            const ws = this._wm.get_workspace_by_index(i);
            const hasWindows = ws
                ? ws.list_windows().some(w => !w.skip_taskbar && !w.is_on_all_workspaces())
                : false;

            if (i === active)
                btn.add_style_class_name('active');
            else
                btn.remove_style_class_name('active');

            if (hasWindows)
                btn.add_style_class_name('occupied');
            else
                btn.remove_style_class_name('occupied');
        }
    }

    destroy() {
        this._destroyed = true;
        this._buttons = [];
        if (this._scrollId && this._box) {
            this._box.disconnect(this._scrollId);
            this._scrollId = 0;
        }
        for (const [obj, id] of this._signals) {
            if (obj && id) {
                try {
                    obj.disconnect(id);
                } catch (_e) {
                    // Already disconnected.
                }
            }
        }
        this._signals = [];
        this._box = null;
        super.destroy();
    }
});

export default class AuroraWorkspacesExtension extends Extension {
    enable() {
        this._indicator = new WorkspaceSwitcherIndicator();
        Main.panel.addToStatusArea('aurora-workspaces', this._indicator, 1, 'left');
        if (this._indicator.menu)
            Main.panel.menuManager?.removeMenu(this._indicator.menu);
    }

    disable() {
        if (this._indicator) {
            this._indicator.destroy();
            this._indicator = null;
        }
    }
}
