import Clutter from 'gi://Clutter';
import Gio from 'gi://Gio';
import GioUnix from 'gi://GioUnix';
import GLib from 'gi://GLib';
import GObject from 'gi://GObject';
import Meta from 'gi://Meta';
import Shell from 'gi://Shell';
import St from 'gi://St';
import {Extension} from 'resource:///org/gnome/shell/extensions/extension.js';
import * as Main from 'resource:///org/gnome/shell/ui/main.js';
import * as PanelMenu from 'resource:///org/gnome/shell/ui/panelMenu.js';
import * as PopupMenu from 'resource:///org/gnome/shell/ui/popupMenu.js';
import * as SystemActions from 'resource:///org/gnome/shell/misc/systemActions.js';

const CATEGORIES = [
    {id: 'favorites', label: 'Favorites', xdg: null},
    {id: 'all', label: 'All', xdg: null},
    {sep: true},
    {id: 'accessories', label: 'Accessories', xdg: ['Utility']},
    {id: 'graphics', label: 'Graphics', xdg: ['Graphics']},
    {id: 'internet', label: 'Internet', xdg: ['Network']},
    {id: 'office', label: 'Office', xdg: ['Office']},
    {id: 'programming', label: 'Programming', xdg: ['Development']},
    {id: 'sound_video', label: 'Sound & Video', xdg: ['AudioVideo', 'Audio', 'Video']},
    {id: 'system', label: 'System Tools', xdg: ['System', 'Settings']},
];

const AppMenuButton = GObject.registerClass(
class AppMenuButton extends PanelMenu.Button {
    _init() {
        super._init(0.0, 'Aurora App Menu', false);
        this.add_style_class_name('aurora-app-menu-panel-button');
        this._destroyed = false;
        this._selectedCat = 'favorites';
        this._catButtons = new Map();
        this._visibleApps = [];
        this._hoverTimeoutId = 0;

        this._shellSettings = new Gio.Settings({schema_id: 'org.gnome.shell'});

        const btnBox = new St.BoxLayout({
            style_class: 'aurora-app-menu-button-box',
            y_align: Clutter.ActorAlign.CENTER,
        });
        btnBox.add_child(new St.Icon({
            icon_name: 'view-app-grid-symbolic',
            style_class: 'aurora-app-menu-icon',
        }));
        this.add_child(btnBox);

        this._buildMenu();

        this._openChangedId = this.menu.connect('open-state-changed', (_menu, isOpen) => {
            if (this._destroyed)
                return;
            if (isOpen) {
                this._searchEntry.set_text('');
                this._selectedCat = 'favorites';
                this._refreshApps();
                GLib.idle_add(GLib.PRIORITY_DEFAULT, () => {
                    if (!this._destroyed && this.menu.isOpen)
                        this._searchEntry.grab_key_focus();
                    return GLib.SOURCE_REMOVE;
                });
            }
        });
    }

    _buildMenu() {
        this.menu.box.add_style_class_name('aurora-app-menu-popup');

        const root = new PopupMenu.PopupBaseMenuItem({
            reactive: false,
            can_focus: false,
        });
        root.add_style_class_name('aurora-app-menu-container-item');

        const vbox = new St.BoxLayout({
            orientation: Clutter.Orientation.VERTICAL,
            style_class: 'aurora-app-menu-root',
            x_expand: true,
        });

        // 1. Search bar
        this._searchEntry = new St.Entry({
            style_class: 'aurora-app-menu-search',
            hint_text: 'Search...',
            can_focus: true,
            x_expand: true,
        });
        this._searchEntry.set_primary_icon(new St.Icon({
            icon_name: 'edit-find-symbolic',
            style_class: 'aurora-app-menu-search-icon',
        }));
        this._searchTextId = this._searchEntry.clutter_text.connect('text-changed', () => {
            this._refreshApps();
        });
        this._searchActivateId = this._searchEntry.clutter_text.connect('activate', () => {
            if (this._visibleApps.length > 0)
                this._launchApp(this._visibleApps[0]);
        });
        vbox.add_child(this._searchEntry);

        // 2. Middle two-column layout: categories (left) + app list (right)
        const mid = new St.BoxLayout({
            style_class: 'aurora-app-menu-middle',
            x_expand: true,
        });

        this._catBox = new St.BoxLayout({
            orientation: Clutter.Orientation.VERTICAL,
            style_class: 'aurora-app-menu-categories',
        });

        for (const cat of CATEGORIES) {
            if (cat.sep) {
                this._catBox.add_child(new St.Widget({
                    style_class: 'aurora-app-menu-cat-sep',
                    x_expand: true,
                }));
                continue;
            }
            const catLabel = new St.Label({
                text: cat.label,
                x_expand: true,
                x_align: Clutter.ActorAlign.START,
                y_align: Clutter.ActorAlign.CENTER,
            });
            catLabel.clutter_text.x_align = Clutter.ActorAlign.START;
            const btn = new St.Button({
                style_class: 'aurora-app-menu-cat-btn',
                x_expand: true,
                x_align: Clutter.ActorAlign.FILL,
                reactive: true,
                can_focus: true,
                track_hover: true,
                child: catLabel,
            });
            btn.connect('clicked', () => this._selectCategory(cat.id));
            btn.connect('notify::hover', () => {
                if (btn.hover && !this._searchEntry.get_text().trim()) {
                    if (this._hoverTimeoutId)
                        GLib.source_remove(this._hoverTimeoutId);
                    this._hoverTimeoutId = GLib.timeout_add(GLib.PRIORITY_DEFAULT, 60, () => {
                        this._hoverTimeoutId = 0;
                        if (!this._destroyed && btn.hover)
                            this._selectCategory(cat.id);
                        return GLib.SOURCE_REMOVE;
                    });
                }
            });
            this._catBox.add_child(btn);
            this._catButtons.set(cat.id, btn);
        }
        mid.add_child(this._catBox);

        this._scrollView = new St.ScrollView({
            style_class: 'aurora-app-menu-scroll',
            hscrollbar_policy: St.PolicyType.NEVER,
            vscrollbar_policy: St.PolicyType.AUTOMATIC,
            x_expand: true,
            y_expand: true,
            overlay_scrollbars: true,
        });
        this._appListBox = new St.BoxLayout({
            orientation: Clutter.Orientation.VERTICAL,
            style_class: 'aurora-app-menu-applist',
            x_expand: true,
        });
        this._scrollView.set_child(this._appListBox);
        mid.add_child(this._scrollView);

        vbox.add_child(mid);

        // 3. Footer: avatar + username on left; lock, settings, power on right
        const footer = new St.BoxLayout({
            style_class: 'aurora-app-menu-footer',
            x_expand: true,
            y_align: Clutter.ActorAlign.CENTER,
        });

        const userName = GLib.get_user_name() || 'user';
        const avatar = new St.Label({
            text: userName.charAt(0).toUpperCase(),
            style_class: 'aurora-app-menu-avatar',
            y_align: Clutter.ActorAlign.CENTER,
        });
        avatar.clutter_text.x_align = Clutter.ActorAlign.CENTER;
        const userLabel = new St.Label({
            text: userName,
            style_class: 'aurora-app-menu-username',
            y_align: Clutter.ActorAlign.CENTER,
            x_expand: true,
        });
        footer.add_child(avatar);
        footer.add_child(userLabel);

        const actions = [
            {
                icon: 'system-lock-screen-symbolic',
                name: 'Lock Screen',
                cb: () => {
                    this.menu.close();
                    Main.screenShield?.lock(true);
                },
            },
            {
                icon: 'preferences-system-symbolic',
                name: 'Settings',
                cb: () => {
                    this.menu.close();
                    const app = Shell.AppSystem.get_default().lookup_app('org.gnome.Settings.desktop');
                    app?.activate();
                },
            },
            {
                icon: 'system-shutdown-symbolic',
                name: 'Power Off',
                cb: () => {
                    this.menu.close();
                    SystemActions.getDefault().activatePowerOff();
                },
            },
        ];

        for (const act of actions) {
            const abtn = new St.Button({
                style_class: 'aurora-app-menu-footer-btn',
                reactive: true,
                can_focus: true,
                track_hover: true,
                accessible_name: act.name,
                child: new St.Icon({
                    icon_name: act.icon,
                    icon_size: 16,
                }),
            });
            abtn.connect('clicked', act.cb);
            footer.add_child(abtn);
        }

        vbox.add_child(footer);

        root.add_child(vbox);
        this.menu.addMenuItem(root);
    }

    _selectCategory(catId) {
        if (this._selectedCat === catId && !this._searchEntry.get_text().trim())
            return;
        this._selectedCat = catId;
        this._refreshApps();
    }

    _getAllVisibleApps() {
        const apps = [];
        for (const app of Gio.AppInfo.get_all()) {
            if (app instanceof GioUnix.DesktopAppInfo && app.should_show())
                apps.push(app);
        }
        apps.sort((a, b) => (a.get_name() || '').localeCompare(b.get_name() || ''));
        return apps;
    }

    _filterByCategory(allApps) {
        if (this._selectedCat === 'all')
            return allApps;

        if (this._selectedCat === 'favorites') {
            const favIds = this._shellSettings.get_strv('favorite-apps');
            const appSys = Shell.AppSystem.get_default();
            const favs = [];
            const seen = new Set();
            for (const id of favIds) {
                if (seen.has(id))
                    continue;
                seen.add(id);
                const app = appSys.lookup_app(id);
                if (app && app.get_app_info()?.should_show())
                    favs.push(app.get_app_info());
            }
            favs.sort((a, b) => (a.get_name() || '').localeCompare(b.get_name() || ''));
            return favs;
        }

        const cat = CATEGORIES.find(c => c.id === this._selectedCat);
        const wanted = new Set(cat?.xdg || []);
        return allApps.filter(appInfo => {
            const raw = appInfo.get_categories?.() || '';
            const parts = raw.split(';').filter(Boolean);
            return parts.some(p => wanted.has(p));
        });
    }

    _refreshApps() {
        if (this._destroyed || !this._appListBox)
            return;

        const query = this._searchEntry.get_text().trim().toLowerCase();
        for (const [id, btn] of this._catButtons) {
            if (!query && id === this._selectedCat)
                btn.add_style_class_name('active');
            else
                btn.remove_style_class_name('active');
        }

        const allApps = this._getAllVisibleApps();
        let filtered;
        if (query) {
            filtered = allApps.filter(appInfo => {
                const name = (appInfo.get_name() || '').toLowerCase();
                const desc = (appInfo.get_description() || '').toLowerCase();
                const exe = (appInfo.get_executable() || '').toLowerCase();
                return name.includes(query) || desc.includes(query) || exe.includes(query);
            });
        } else {
            filtered = this._filterByCategory(allApps);
        }

        this._visibleApps = filtered;
        this._appListBox.destroy_all_children();

        for (const appInfo of filtered) {
            const row = new St.Button({
                style_class: 'aurora-app-menu-app-btn',
                reactive: true,
                can_focus: true,
                track_hover: true,
                x_expand: true,
                x_align: Clutter.ActorAlign.FILL,
            });
            const box = new St.BoxLayout({
                style_class: 'aurora-app-menu-app-row',
                x_expand: true,
                x_align: Clutter.ActorAlign.START,
                y_align: Clutter.ActorAlign.CENTER,
            });
            box.add_child(new St.Icon({
                gicon: appInfo.get_icon(),
                icon_size: 20,
                style_class: 'aurora-app-menu-app-icon',
            }));
            box.add_child(new St.Label({
                text: appInfo.get_name() || appInfo.get_id(),
                style_class: 'aurora-app-menu-app-label',
                y_align: Clutter.ActorAlign.CENTER,
            }));
            row.set_child(box);
            row.connect('clicked', () => this._launchApp(appInfo));
            this._appListBox.add_child(row);
        }
    }

    _launchApp(appInfo) {
        this.menu.close();
        try {
            const shellApp = Shell.AppSystem.get_default().lookup_app(appInfo.get_id());
            if (shellApp) {
                shellApp.activate();
                return;
            }
            appInfo.launch([], global.create_app_launch_context(0, -1));
        } catch (err) {
            logError(err, `aurora-app-menu: failed to launch ${appInfo.get_id()}`);
        }
    }

    destroy() {
        this._destroyed = true;
        if (this._hoverTimeoutId) {
            GLib.source_remove(this._hoverTimeoutId);
            this._hoverTimeoutId = 0;
        }
        if (this._openChangedId && this.menu) {
            this.menu.disconnect(this._openChangedId);
            this._openChangedId = 0;
        }
        if (this._searchTextId && this._searchEntry) {
            this._searchEntry.clutter_text.disconnect(this._searchTextId);
            this._searchTextId = 0;
        }
        if (this._searchActivateId && this._searchEntry) {
            this._searchEntry.clutter_text.disconnect(this._searchActivateId);
            this._searchActivateId = 0;
        }
        this._catButtons.clear();
        this._visibleApps = [];
        this._shellSettings = null;
        super.destroy();
    }
});

export default class AuroraAppMenuExtension extends Extension {
    enable() {
        this._button = new AppMenuButton();
        Main.panel.addToStatusArea('aurora-app-menu', this._button, 0, 'left');

        this._settings = this.getSettings();
        Main.wm.addKeybinding(
            'toggle-menu-shortcut',
            this._settings,
            Meta.KeyBindingFlags.IGNORE_AUTOREPEAT,
            Shell.ActionMode.NORMAL | Shell.ActionMode.OVERVIEW,
            () => {
                if (Main.overview.visible)
                    Main.overview.hide();
                this._button?.menu.toggle();
            }
        );
    }

    disable() {
        Main.wm.removeKeybinding('toggle-menu-shortcut');
        this._settings = null;
        if (this._button) {
            this._button.destroy();
            this._button = null;
        }
    }
}
