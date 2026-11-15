#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PORT="${PORT:-8000}"
API="http://127.0.0.1:${PORT}"
PYTHON="$ROOT_DIR/.venv/bin/python"
REQ_STAMP="$ROOT_DIR/.venv/.requirements.sha256"
LOG_FILE="$ROOT_DIR/.roboteyes-web.log"
SERVICE_NAME="roboteyes-web.service"
SERVICE_DIR="$HOME/.config/systemd/user"
AUTOSTART_DIR="$HOME/.config/autostart"
SERVICE_FILE="$SERVICE_DIR/$SERVICE_NAME"
AUTOSTART_FILE="$AUTOSTART_DIR/roboteyes-web-kiosk.desktop"

usage() {
  cat <<EOF
Usage: ./start.sh [option]

  (no option)          Start the server (if needed) and put the saved startup
                       choice on the screen: eyes, Home Assistant or nothing.
                       This is what runs at desktop login after --install.
  --install            Install the user systemd service + desktop autostart.
  --uninstall          Remove the service and the autostart entry.
  --show TARGET        Show TARGET on the screen now: roboteyes | homeassistant | off
  --serve              Run only the backend in the foreground (used by systemd).
  -h, --help           This help.

The startup choice and the Home Assistant URL are set on http://<pi>:${PORT}/config
(card "Kiosk display") or with the API, and saved in ~/.config/roboteyes-web/kiosk.json.
EOF
}

ensure_venv() {
  if [[ ! -x "$PYTHON" ]]; then
    python3 -m venv "$ROOT_DIR/.venv"
  fi
  # Reinstall only when requirements.txt changed (fast logins, works offline).
  local want
  want="$(sha256sum "$ROOT_DIR/requirements.txt" | cut -d' ' -f1)"
  if [[ ! -f "$REQ_STAMP" ]] || [[ "$(cat "$REQ_STAMP")" != "$want" ]]; then
    "$ROOT_DIR/.venv/bin/pip" install -q -r "$ROOT_DIR/requirements.txt"
    echo "$want" > "$REQ_STAMP"
  fi
}

server_ready() {
  "$PYTHON" -c "import urllib.request; urllib.request.urlopen('${API}/api/state', timeout=0.5)" >/dev/null 2>&1
}

ensure_server() {
  if server_ready; then
    return 0
  fi
  if systemctl --user cat "$SERVICE_NAME" >/dev/null 2>&1; then
    systemctl --user start "$SERVICE_NAME"
  else
    nohup "$PYTHON" "$ROOT_DIR/app.py" >"$LOG_FILE" 2>&1 &
  fi
  for _ in $(seq 1 150); do
    server_ready && return 0
    sleep 0.2
  done
  echo "RobotEyes WEB: server did not start (see $LOG_FILE or: journalctl --user -u $SERVICE_NAME)" >&2
  exit 1
}

api_post() {  # api_post <path> [json]
  local body="${2:-}"
  [[ -n "$body" ]] || body='{}'
  "$PYTHON" - "$API$1" "$body" <<'PY'
import json, sys, urllib.request
req = urllib.request.Request(sys.argv[1], data=sys.argv[2].encode(), headers={"Content-Type": "application/json"})
result = json.load(urllib.request.urlopen(req, timeout=20))
if result.get("ok"):
    print(f"RobotEyes WEB: screen shows '{result.get('current')}'")
else:
    print(f"RobotEyes WEB: {result.get('error')}", file=sys.stderr)
    sys.exit(1)
PY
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
Environment=PORT=$PORT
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
Comment=Show the saved kiosk choice (eyes / Home Assistant / nothing) at login
Exec=$ROOT_DIR/start.sh
Terminal=false
X-GNOME-Autostart-enabled=true
NoDisplay=false
EOF

  chmod 644 "$SERVICE_FILE" "$AUTOSTART_FILE"
  systemctl --user daemon-reload
  systemctl --user enable --now "$SERVICE_NAME"
  # Keep the server running without an open login session (boot without SSH/desktop).
  loginctl enable-linger "$USER" 2>/dev/null || true
}

uninstall_desktop_integration() {
  systemctl --user stop roboteyes-kiosk.service 2>/dev/null || true
  systemctl --user disable --now "$SERVICE_NAME" 2>/dev/null || true
  rm -f "$SERVICE_FILE" "$AUTOSTART_FILE"
  systemctl --user daemon-reload || true
}

case "${1:-}" in
  -h|--help)
    usage
    ;;
  --serve)
    ensure_venv
    exec "$PYTHON" "$ROOT_DIR/app.py"
    ;;
  --install)
    ensure_venv
    install_desktop_integration
    echo "RobotEyes WEB installed."
    echo "- Server service:     $SERVICE_FILE"
    echo "- Desktop autostart:  $AUTOSTART_FILE"
    echo "- Config page:        http://$(hostname -I 2>/dev/null | awk '{print $1}'):${PORT}/config"
    ;;
  --uninstall)
    uninstall_desktop_integration
    echo "RobotEyes WEB service and autostart removed."
    ;;
  --show)
    target="${2:-}"
    [[ -n "$target" ]] || { usage; exit 2; }
    ensure_venv
    ensure_server
    api_post /api/kiosk/show "{\"target\": \"$target\"}"
    ;;
  "")
    ensure_venv
    ensure_server
    api_post /api/kiosk/startup
    ;;
  *)
    usage
    exit 2
    ;;
esac
