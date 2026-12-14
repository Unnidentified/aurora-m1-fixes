#!/usr/bin/env python3
"""Configure GNOME Shell for 1:1 visual and workflow parity with Budgie."""

import io
import json
import os
import shutil
import subprocess
import sys
import urllib.request
import zipfile

EXTENSIONS = [
    "dash-to-panel@jderose9.github.com",
    "appindicatorsupport@rgcjonas.gmail.com",
    "caffeine@patapon.info",
]

DISABLED_EXTENSIONS = [
    "dash-to-dock@micxgx.gmail.com",
    "just-perfection-desktop@just-perfection",
    "aurora-topbar@aurorasilicon.org",
    "background-logo@fedorahosted.org",
]

LOCAL_EXTENSIONS = [
    "aurora-cmd-clipboard@aurorasilicon.org",
    "aurora-workspaces@aurorasilicon.org",
    "aurora-panel-tweaks@aurorasilicon.org",
    "aurora-app-menu@aurorasilicon.org",
]

BUDGIE_HIDE_DESKTOPS = [
    "org.buddiesofbudgie.DisplayConfig.desktop",
]
FAVORITE_APPS = [
    "brave-origin-nightly.desktop",
    "org.gnome.Nautilus.desktop",
    "org.localsend.localsend_app.desktop",
    "org.gnome.TextEditor.desktop",
    "t3code.desktop",
    "org.gnome.Ptyxis.desktop",
]


def hide_budgie_desktop_entries():
    src_dir = "/usr/share/applications"
    dst_dir = os.path.expanduser("~/.local/share/applications")
    os.makedirs(dst_dir, exist_ok=True)
    for name in BUDGIE_HIDE_DESKTOPS:
        src = os.path.join(src_dir, name)
        dst = os.path.join(dst_dir, name)
        if not os.path.exists(src):
            continue
        with open(src, "r", encoding="utf-8") as handle:
            lines = [
                line for line in handle.read().splitlines()
                if not line.startswith("OnlyShowIn=")
            ]
        lines.append("OnlyShowIn=Budgie;")
        with open(dst, "w", encoding="utf-8") as handle:
            handle.write("\n".join(lines) + "\n")
        print(f"==> Hid {name} outside Budgie via {dst}")


def ensure_t3code_theme_icon(mod_dir):
    svg_src = os.path.join(mod_dir, "icons", "t3code.svg")
    theme_dir = os.path.expanduser("~/.local/share/icons/Gruvbox-Mono")
    if os.path.isfile(svg_src) and os.path.isdir(theme_dir):
        for sub in ("16", "scalable"):
            apps_dir = os.path.join(theme_dir, "apps", sub)
            if not os.path.isdir(apps_dir):
                continue
            dst = os.path.join(apps_dir, "t3code.svg")
            shutil.copy2(svg_src, dst)
            for alias in ("com.t3tools.T3Code.svg", "com.t3tools.t3code.svg"):
                link_path = os.path.join(apps_dir, alias)
                if os.path.lexists(link_path):
                    os.remove(link_path)
                os.symlink("t3code.svg", link_path)
        if shutil.which("gtk-update-icon-cache"):
            subprocess.run(["gtk-update-icon-cache", "-f", theme_dir], check=False)
        print(f"==> Installed Gruvbox-Mono T3 Code icon into {theme_dir}")

    apps = os.path.expanduser("~/.local/share/applications")
    for fname, need_wmclass in (
        ("t3code.desktop", True),
        ("com.t3tools.T3Code.desktop", False),
    ):
        path = os.path.join(apps, fname)
        if not os.path.exists(path):
            continue
        with open(path, "r", encoding="utf-8") as handle:
            lines = handle.read().splitlines()
        out = []
        saw_icon = False
        saw_wm = False
        for line in lines:
            if line.startswith("Icon="):
                out.append("Icon=t3code")
                saw_icon = True
            else:
                if line.startswith("StartupWMClass="):
                    saw_wm = True
                out.append(line)
        if not saw_icon:
            out.append("Icon=t3code")
        if need_wmclass and not saw_wm:
            out.append("StartupWMClass=com.t3tools.T3Code")
        with open(path, "w", encoding="utf-8") as handle:
            handle.write("\n".join(out) + "\n")
        print(f"==> Updated {path} to use Icon=t3code")


def gnome_major_version():
    out = subprocess.check_output(["gnome-shell", "--version"], text=True).strip()
    ver = out.split()[-1]
    return ver.split(".")[0]


def install_ego_extension(uuid, major, ext_dir):
    target = os.path.join(ext_dir, uuid)
    if os.path.isdir(target):
        print(f"==> Extension already installed: {uuid}")
        return
    info_url = f"https://extensions.gnome.org/extension-info/?uuid={uuid}"
    with urllib.request.urlopen(info_url, timeout=20) as resp:
        data = json.load(resp)
    svm = data.get("shell_version_map", {})
    if major not in svm:
        raise RuntimeError(f"{uuid} does not advertise GNOME {major} support")
    pk = svm[major]["pk"]
    dl_url = (
        f"https://extensions.gnome.org/download-extension/"
        f"{uuid}.shell-extension.zip?version_tag={pk}"
    )
    print(f"==> Downloading {uuid} (GNOME {major}, pk={pk})")
    with urllib.request.urlopen(dl_url, timeout=30) as resp:
        payload = resp.read()
    os.makedirs(target, exist_ok=True)
    with zipfile.ZipFile(io.BytesIO(payload)) as zf:
        zf.extractall(target)
    schemas = os.path.join(target, "schemas")
    if os.path.isdir(schemas):
        subprocess.run(["glib-compile-schemas", schemas], check=True)


def gset(schema, key, val, schemadir=None):
    cmd = ["gsettings"]
    if schemadir:
        cmd += ["--schemadir", schemadir]
    cmd += ["set", schema, key, val]
    subprocess.run(cmd, check=True)


def main():
    mod_dir = os.path.dirname(os.path.abspath(__file__))
    ext_dir = os.path.expanduser("~/.local/share/gnome-shell/extensions")
    os.makedirs(ext_dir, exist_ok=True)

    major = gnome_major_version()
    for uuid in EXTENSIONS:
        install_ego_extension(uuid, major, ext_dir)

    for uuid in LOCAL_EXTENSIONS:
        src = os.path.join(mod_dir, uuid)
        dst = os.path.join(ext_dir, uuid)
        if os.path.exists(dst):
            shutil.rmtree(dst)
        shutil.copytree(src, dst)
        schemas = os.path.join(dst, "schemas")
        if os.path.isdir(schemas):
            subprocess.run(["glib-compile-schemas", schemas], check=True)
        print(f"==> Installed {dst}")

    hide_budgie_desktop_entries()
    ensure_t3code_theme_icon(mod_dir)

    dtp_schemas = os.path.join(ext_dir, "dash-to-panel@jderose9.github.com", "schemas")

    # Interface & theme parity
    gset("org.gnome.desktop.interface", "color-scheme", "'prefer-dark'")
    gset("org.gnome.desktop.interface", "gtk-theme", "'Pocillo-dark'")
    gset("org.gnome.desktop.interface", "icon-theme", "'Gruvbox-Mono'")
    gset("org.gnome.desktop.interface", "cursor-theme", "'macOS-White'")
    gset("org.gnome.desktop.interface", "cursor-size", "24")
    gset("org.gnome.desktop.interface", "font-name", "'Adwaita Sans 11'")
    gset("org.gnome.desktop.interface", "document-font-name", "'Adwaita Sans 11'")
    gset("org.gnome.desktop.interface", "monospace-font-name", "'Adwaita Mono 11'")
    gset("org.gnome.desktop.interface", "clock-format", "'12h'")
    gset("org.gnome.desktop.interface", "clock-show-date", "false")
    gset("org.gnome.desktop.interface", "clock-show-weekday", "false")
    gset("org.gnome.desktop.interface", "show-battery-percentage", "true")

    # Background parity
    bg = os.path.expanduser("~/.config/background")
    if os.path.exists(bg):
        uri = f"'file://{bg}'"
        gset("org.gnome.desktop.background", "picture-uri", uri)
        gset("org.gnome.desktop.background", "picture-uri-dark", uri)
        gset("org.gnome.desktop.background", "picture-options", "'zoom'")

    # Peripherals
    gset("org.gnome.desktop.peripherals.keyboard", "delay", "uint32 500")
    gset("org.gnome.desktop.peripherals.keyboard", "repeat-interval", "uint32 83")
    gset("org.gnome.desktop.peripherals.touchpad", "natural-scroll", "true")
    gset("org.gnome.desktop.peripherals.touchpad", "two-finger-scrolling-enabled", "true")
    gset("org.gnome.desktop.peripherals.touchpad", "disable-while-typing", "true")

    # Shell extensions, pinned apps & workspace/overlay parity
    gset("org.gnome.mutter", "overlay-key", "'Control_L'")
    gset("org.gnome.mutter", "locate-pointer-key", "''")
    gset("org.gnome.mutter", "dynamic-workspaces", "false")
    gset("org.gnome.desktop.wm.preferences", "num-workspaces", "4")
    gset("org.gnome.shell", "favorite-apps", repr(FAVORITE_APPS))
    gset("org.gnome.shell", "disabled-extensions", repr(DISABLED_EXTENSIONS))
    gset(
        "org.gnome.shell",
        "enabled-extensions",
        repr(EXTENSIONS + LOCAL_EXTENSIONS),
    )
    gset("org.gnome.shell.keybindings", "toggle-message-tray", "[]")
    gset("org.gnome.shell.keybindings", "toggle-application-view", "[]")

    # Dash to Panel: single 36px dark bottom taskbar, no top bar
    dtp = "org.gnome.shell.extensions.dash-to-panel"
    gset(dtp, "panel-positions", "'{\"0\":\"BOTTOM\"}'", dtp_schemas)
    gset(dtp, "panel-sizes", "'{\"0\":36}'", dtp_schemas)
    gset(dtp, "stockgs-keep-top-panel", "false", dtp_schemas)
    gset(dtp, "stockgs-keep-dash", "false", dtp_schemas)
    gset(dtp, "hide-overview-on-startup", "true", dtp_schemas)
    gset(dtp, "show-activities-button", "false", dtp_schemas)
    gset(dtp, "show-favorites", "true", dtp_schemas)
    gset(dtp, "show-running-apps", "true", dtp_schemas)
    gset(dtp, "group-apps", "true", dtp_schemas)
    gset(dtp, "trans-use-custom-bg", "true", dtp_schemas)
    gset(dtp, "trans-bg-color", "'#141414'", dtp_schemas)
    gset(dtp, "trans-use-custom-opacity", "true", dtp_schemas)
    gset(dtp, "trans-panel-opacity", "0.95", dtp_schemas)
    gset(dtp, "trans-use-dynamic-opacity", "false", dtp_schemas)
    gset(dtp, "dot-position", "'BOTTOM'", dtp_schemas)
    gset(dtp, "dot-style-focused", "'METRO'", dtp_schemas)
    gset(dtp, "dot-style-unfocused", "'DOTS'", dtp_schemas)
    gset(dtp, "dot-color-override", "true", dtp_schemas)
    gset(dtp, "dot-color-dominant", "false", dtp_schemas)
    gset(dtp, "dot-color-1", "'#7eb88c'", dtp_schemas)
    gset(dtp, "focus-highlight", "true", dtp_schemas)
    gset(dtp, "focus-highlight-color", "'#ffffff'", dtp_schemas)
    gset(dtp, "focus-highlight-opacity", "12", dtp_schemas)
    gset(dtp, "appicon-margin", "2", dtp_schemas)
    gset(dtp, "appicon-padding", "4", dtp_schemas)
    gset(dtp, "leftbox-padding", "0", dtp_schemas)
    gset(dtp, "tray-size", "16", dtp_schemas)
    gset(dtp, "tray-padding", "4", dtp_schemas)
    gset(dtp, "status-icon-padding", "0", dtp_schemas)
    gset(dtp, "showdesktop-button-width", "10", dtp_schemas)
    gset(dtp, "extension-version", "74", dtp_schemas)

    elem_pos = {
        "0": [
            {"element": "showAppsButton", "visible": False, "position": "stackedTL"},
            {"element": "activitiesButton", "visible": False, "position": "stackedTL"},
            {"element": "leftBox", "visible": True, "position": "stackedTL"},
            {"element": "taskbar", "visible": True, "position": "stackedTL"},
            {"element": "centerBox", "visible": True, "position": "stackedBR"},
            {"element": "rightBox", "visible": True, "position": "stackedBR"},
            {"element": "dateMenu", "visible": True, "position": "stackedBR"},
            {"element": "systemMenu", "visible": True, "position": "stackedBR"},
            {"element": "desktopButton", "visible": True, "position": "stackedBR"},
        ]
    }
    gset(dtp, "panel-element-positions", "'" + json.dumps(elem_pos) + "'", dtp_schemas)

    # Custom keybindings: Linshot (Cmd+C/V handled natively by aurora-cmd-clipboard)
    linshot = os.path.expanduser("~/.local/bin/linshot")
    base = "/org/gnome/settings-daemon/plugins/media-keys/custom-keybindings"
    bindings = [
        ("custom0", "Linshot full screenshot", f"{linshot} full", "<Super><Shift>3"),
        ("custom1", "Linshot region screenshot", f"{linshot} region", "<Super><Shift>4"),
    ]
    paths = [f"{base}/{cid}/" for cid, _, _, _ in bindings]
    gset("org.gnome.settings-daemon.plugins.media-keys", "custom-keybindings", repr(paths))
    for cid, name, cmd, key in bindings:
        p = f"org.gnome.settings-daemon.plugins.media-keys.custom-keybinding:{base}/{cid}/"
        gset(p, "name", repr(name))
        gset(p, "command", repr(cmd))
        gset(p, "binding", repr(key))

    if "gnome" in os.environ.get("XDG_CURRENT_DESKTOP", "").lower():
        subprocess.run(
            ["systemctl", "--user", "stop", "aurora-color.service"],
            check=False,
        )

    print("GNOME 1:1 Budgie parity configured. Budgie remains available at GDM login.")


if __name__ == "__main__":
    sys.exit(main())
