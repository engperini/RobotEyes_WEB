#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PORT="${PORT:-8000}"
HOST="${HOST:-127.0.0.1}"
URL="${ROBOTEYES_URL:-http://${HOST}:${PORT}/}"
PYTHON="$ROOT_DIR/.venv/bin/python"
LOG_FILE="$ROOT_DIR/.roboteyes-web.log"
SERVICE_DIR="$HOME/.config/systemd/user"
AUTOSTART_DIR="$HOME/.config/autostart"
SERVICE_FILE="$SERVICE_DIR/roboteyes-web.service"
AUTOSTART_FILE="$AUTOSTART_DIR/roboteyes-web-kiosk.desktop"
MODE="launch"
SERVER_PID=""
STARTED_SERVER=0

case "${1:-}" in
  --install)
    MODE="install"
    shift
    ;;
  --serve)
    MODE="serve"
    shift
    ;;
  --help|-h)
    cat <<EOF
Usage: ./start.sh [--install|--serve]

  no args     Start the backend and, when a desktop session is available,
              open the browser in fullscreen/kiosk mode.
  --install   Install the user systemd service and desktop autostart entry.
  --serve     Run only the backend in the foreground (for systemd).
EOF
    exit 0
    ;;
esac

ensure_venv() {
  if [[ ! -x "$PYTHON" ]]; then
    python3 -m venv "$ROOT_DIR/.venv"
  fi
  "$ROOT_DIR/.venv/bin/pip" install -r "$ROOT_DIR/requirements.txt"
}

server_ready() {
  python3 - <<PY >/dev/null 2>&1
import urllib.request
urllib.request.urlopen("http://127.0.0.1:${PORT}/api/state", timeout=0.5)
PY
}

start_server_if_needed() {
  if server_ready; then
    return 0
  fi

  "$PYTHON" "$ROOT_DIR/app.py" >"$LOG_FILE" 2>&1 &
  SERVER_PID=$!
  STARTED_SERVER=1

  for _ in {1..100}; do
    if server_ready; then
      return 0
    fi
    sleep 0.2
  done

  echo "RobotEyes WEB: server did not start. See $LOG_FILE"
  if [[ -n "$SERVER_PID" ]] && kill -0 "$SERVER_PID" 2>/dev/null; then
    kill "$SERVER_PID" 2>/dev/null || true
  fi
  exit 1
}

cleanup() {
  if [[ "$STARTED_SERVER" -eq 1 ]] && [[ -n "$SERVER_PID" ]] && kill -0 "$SERVER_PID" 2>/dev/null; then
    kill "$SERVER_PID" 2>/dev/null || true
    wait "$SERVER_PID" 2>/dev/null || true
  fi
}

install_desktop_integration() {
  mkdir -p "$SERVICE_DIR" "$AUTOSTART_DIR"

  cat > "$SERVICE_FILE" <<EOF
[Unit]
Description=RobotEyes WEB server
After=network-online.target
Wants=network-online.target

[Service]
Type=simple
WorkingDirectory=$ROOT_DIR
ExecStart=$ROOT_DIR/start.sh --serve
Restart=always
RestartSec=2

[Install]
WantedBy=default.target
EOF

  cat > "$AUTOSTART_FILE" <<EOF
[Desktop Entry]
Type=Application
Name=RobotEyes WEB Kiosk
Comment=Open RobotEyes WEB in fullscreen at login
Exec=$ROOT_DIR/start.sh
Terminal=false
X-GNOME-Autostart-enabled=true
NoDisplay=false
EOF

  chmod 644 "$SERVICE_FILE" "$AUTOSTART_FILE"

  if command -v systemctl >/dev/null 2>&1; then
    systemctl --user daemon-reload || true
    systemctl --user enable --now roboteyes-web.service || true
  fi
}

open_browser() {
  local browser=""
  if command -v chromium-browser >/dev/null 2>&1; then
    browser="chromium-browser"
  elif command -v chromium >/dev/null 2>&1; then
    browser="chromium"
  elif command -v google-chrome >/dev/null 2>&1; then
    browser="google-chrome"
  elif command -v google-chrome-stable >/dev/null 2>&1; then
    browser="google-chrome-stable"
  fi

  if [[ -z "$browser" ]]; then
    echo "RobotEyes WEB: browser not found. Open ${URL} manually."
    echo "RobotEyes WEB: server stays running at ${URL}"
    if [[ "$STARTED_SERVER" -eq 1 ]]; then
      wait "$SERVER_PID"
    fi
    exit 0
  fi

  trap cleanup EXIT INT TERM
  "$browser" \
    --kiosk \
    --start-fullscreen \
    --noerrdialogs \
    --disable-infobars \
    --disable-session-crashed-bubble \
    --incognito \
    --password-store=basic \
    "$URL" &
  BROWSER_PID=$!
  wait "$BROWSER_PID"
}

ensure_venv

if [[ "$MODE" == "install" ]]; then
  install_desktop_integration
  echo "RobotEyes WEB installed."
  echo "- Server service: $SERVICE_FILE"
  echo "- Desktop autostart: $AUTOSTART_FILE"
  echo "- Manual launch: $ROOT_DIR/start.sh"
  exit 0
fi

if [[ "$MODE" == "serve" ]]; then
  exec "$PYTHON" "$ROOT_DIR/app.py"
fi

if [[ -z "${DISPLAY:-}" && -z "${WAYLAND_DISPLAY:-}" ]]; then
  exec "$PYTHON" "$ROOT_DIR/app.py"
fi

start_server_if_needed
open_browser
