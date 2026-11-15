"""Kiosk display manager: decides what the Pi screen shows in fullscreen.

Targets:
- ``roboteyes``     the eyes page served by this app
- ``homeassistant`` any URL (usually a Home Assistant dashboard)
- ``off``           no kiosk browser; the normal desktop stays visible

The browser runs as a transient systemd user unit (``roboteyes-kiosk``), so
restarting the RobotEyes server never closes the screen, and switching is just
"stop the unit, start it again with another URL".

Settings live in ``~/.config/roboteyes-web/kiosk.json`` (outside the repo).
"""

from __future__ import annotations

import glob
import json
import os
import shutil
import subprocess
from pathlib import Path
from typing import Any, Dict

TARGETS = ("roboteyes", "homeassistant", "off")
UNIT = "roboteyes-kiosk"

CONFIG_DIR = Path(os.environ.get("XDG_CONFIG_HOME", Path.home() / ".config")) / "roboteyes-web"
SETTINGS_FILE = CONFIG_DIR / "kiosk.json"
PROFILES_DIR = Path(os.environ.get("XDG_STATE_HOME", Path.home() / ".local" / "state")) / "roboteyes-web"

DEFAULTS: Dict[str, Any] = {
    # What to show when the desktop session starts (login/boot).
    "startup": "roboteyes",
    "roboteyes_url": "http://127.0.0.1:{port}/",
    "homeassistant_url": "http://127.0.0.1:8123/",
}



def load_settings() -> Dict[str, Any]:
    data = dict(DEFAULTS)
    try:
        data.update(json.loads(SETTINGS_FILE.read_text(encoding="utf-8")))
    except (FileNotFoundError, ValueError):
        pass
    if data.get("startup") not in TARGETS:
        data["startup"] = DEFAULTS["startup"]
    return data


def save_settings(changes: Dict[str, Any]) -> Dict[str, Any]:
    data = load_settings()
    if "startup" in changes:
        if changes["startup"] not in TARGETS:
            raise ValueError(f"startup must be one of {', '.join(TARGETS)}")
        data["startup"] = changes["startup"]
    for key in ("homeassistant_url", "roboteyes_url"):
        if key in changes:
            url = str(changes[key]).strip()
            if not url.startswith(("http://", "https://")):
                raise ValueError(f"{key} must start with http:// or https://")
            data[key] = url
    CONFIG_DIR.mkdir(parents=True, exist_ok=True)
    tmp = SETTINGS_FILE.with_suffix(".tmp")
    tmp.write_text(json.dumps(data, indent=2) + "\n", encoding="utf-8")
    os.replace(tmp, SETTINGS_FILE)
    return data


def _browser() -> str | None:
    for name in ("chromium-browser", "chromium", "google-chrome", "google-chrome-stable"):
        path = shutil.which(name)
        if path:
            return path
    return None


def _display_env() -> Dict[str, str] | None:
    """Find the graphical session of this user (Wayland first, then X11)."""
    runtime = os.environ.get("XDG_RUNTIME_DIR") or f"/run/user/{os.getuid()}"
    env: Dict[str, str] = {}
    wayland = os.environ.get("WAYLAND_DISPLAY")
    if not wayland:
        sockets = sorted(p for p in glob.glob(os.path.join(runtime, "wayland-*")) if not p.endswith(".lock"))
        wayland = os.path.basename(sockets[0]) if sockets else ""
    if wayland:
        env["WAYLAND_DISPLAY"] = wayland
    display = os.environ.get("DISPLAY") or (":0" if os.path.exists("/tmp/.X11-unix/X0") else "")
    if display:
        env["DISPLAY"] = display
    if not env:
        return None
    env["XDG_RUNTIME_DIR"] = runtime
    return env


def _systemctl(*args: str) -> subprocess.CompletedProcess:
    return subprocess.run(["systemctl", "--user", *args], capture_output=True, text=True, timeout=15)


def is_running() -> bool:
    return _systemctl("is-active", "--quiet", UNIT).returncode == 0


def current_target() -> str:
    """What the screen shows now, read from the running unit (survives server restarts)."""
    if not is_running():
        return "off"
    exec_start = _systemctl("show", UNIT, "-p", "ExecStart", "--value").stdout
    for target in TARGETS:
        if f"chromium-{target}" in exec_start:
            return target
    return "off"


def status() -> Dict[str, Any]:
    current = current_target()
    return {
        "current": current,
        "running": current != "off",
        "display_found": _display_env() is not None,
        "browser": _browser(),
        "targets": list(TARGETS),
        "settings": load_settings(),
    }


def show(target: str, port: int) -> Dict[str, Any]:
    """Put ``target`` on the screen now (does not change the startup choice)."""
    if target not in TARGETS:
        raise ValueError(f"target must be one of {', '.join(TARGETS)}")

    _systemctl("stop", UNIT)
    _systemctl("reset-failed", UNIT)
    if target == "off":
        return status()

    browser = _browser()
    if browser is None:
        raise RuntimeError("Chromium not found; install it with: sudo apt install chromium")
    env = _display_env()
    if env is None:
        raise RuntimeError("No desktop session found (is the Pi logged in to the desktop?)")

    settings = load_settings()
    url = settings[f"{target}_url"].format(port=port)
    # One persistent profile per target: Home Assistant keeps its login.
    profile = PROFILES_DIR / f"chromium-{target}"
    profile.mkdir(parents=True, exist_ok=True)

    cmd = ["systemd-run", "--user", f"--unit={UNIT}", "--collect", "--quiet"]
    for key, value in env.items():
        cmd.append(f"--setenv={key}={value}")
    cmd += [
        browser,
        "--kiosk",
        "--start-fullscreen",
        "--noerrdialogs",
        "--disable-infobars",
        "--disable-session-crashed-bubble",
        "--no-first-run",
        "--password-store=basic",
        "--check-for-update-interval=31536000",
        f"--user-data-dir={profile}",
        "--ozone-platform-hint=auto",
        url,
    ]
    result = subprocess.run(cmd, capture_output=True, text=True, timeout=15)
    if result.returncode != 0:
        raise RuntimeError(result.stderr.strip() or "systemd-run failed")
    return status()


def show_startup(port: int) -> Dict[str, Any]:
    return show(load_settings()["startup"], port)
