# RobotEyes WEB

RobotEyes WEB is the browser-based version of RobotEyes for Raspberry Pi.
It uses a FastAPI backend, a Canvas 2D frontend, and Chromium kiosk/fullscreen mode.

Use this repo when you want:
- the eyes shown on a Raspberry Pi desktop or kiosk screen
- live control through HTTP/WebSocket
- a web UI for configuration and remote interaction

If you need the standalone ESP32/OLED firmware instead, use `RobotEyes_ESP-IDF`.

## What this project does

- runs a local FastAPI server on port 8000
- serves a fullscreen browser view with only the eyes
- serves a second page with the full configuration panel
- keeps the eye state updated in real time
- exposes the same eye commands through an API
- can auto-start on login in kiosk mode
- lets you choose what the Pi screen shows (the eyes, a Home Assistant dashboard, or nothing) and switch it on demand

## Main pages

- `/` = eyes only, fullscreen-friendly, no controls
- `/config` = full configuration page with state and controls
- `/api/state` = current state snapshot as JSON
- `/api/functions` = list of available functions and parameters
- `/api/call` = execute a function remotely
- `/ws` = WebSocket stream with live state updates

## Quick start

On a Raspberry Pi with the desktop (Raspberry Pi OS Bookworm/Trixie, Wayland or X11):

```bash
sudo apt install -y python3-venv chromium
git clone https://github.com/engperini/RobotEyes_WEB.git
cd RobotEyes_WEB
./start.sh --install   # once: server as a user service + kiosk at every login
./start.sh             # show the saved kiosk choice right now
```

`./start.sh` creates the virtual environment the first time (and again only when
`requirements.txt` changes), starts the backend if it is not running, and puts the
saved kiosk choice on the screen.

If you are connecting from another machine on the same network, open:

```text
http://<raspberry-pi-ip>:8000/
```

To open the configuration page:

```text
http://<raspberry-pi-ip>:8000/config
```

## Kiosk display: eyes, Home Assistant or nothing

The screen can show one of three targets:

| target | what the screen shows |
|---|---|
| `roboteyes` | the eyes (`http://127.0.0.1:8000/`) |
| `homeassistant` | any URL, usually a Home Assistant dashboard |
| `off` | no kiosk browser; the normal desktop |

There are two separate things:
- **At startup**: saved choice used at every boot/login.
- **Show now**: switches the screen immediately, without changing the startup choice.

### From the config page

Open `http://<raspberry-pi-ip>:8000/config` and use the **kiosk display** card:
buttons to show each target now, plus the startup choice and the Home Assistant URL
(for example `http://127.0.0.1:8123/lovelace/0`). Settings are saved in
`~/.config/roboteyes-web/kiosk.json`.

Each target has its own browser profile in `~/.local/state/roboteyes-web/`, so Home
Assistant keeps its login: log in once on the Pi screen and it stays logged in.

### From the command line

```bash
./start.sh --show roboteyes
./start.sh --show homeassistant
./start.sh --show off
```

### From the API

```bash
curl http://127.0.0.1:8000/api/kiosk                                   # status + settings
curl -X POST http://127.0.0.1:8000/api/kiosk/show \
  -H "Content-Type: application/json" -d '{"target":"homeassistant"}'        # switch now
curl -X POST http://127.0.0.1:8000/api/kiosk/settings \
  -H "Content-Type: application/json" \
  -d '{"startup":"roboteyes","homeassistant_url":"http://127.0.0.1:8123/lovelace/0"}'
```

### From Home Assistant

Add to `configuration.yaml` (Home Assistant on the same Pi; otherwise use the Pi IP):

```yaml
rest_command:
  tela_kiosk:
    url: "http://127.0.0.1:8000/api/kiosk/show"
    method: POST
    content_type: "application/json"
    payload: '{"target": "{{ target }}"}'
```

Then call it from a script, automation or dashboard button:

```yaml
action: rest_command.tela_kiosk
data:
  target: roboteyes   # or homeassistant / off
```

### How the switch works

The kiosk browser runs as a transient systemd user unit, `roboteyes-kiosk`. Switching
stops that unit and starts it again with the new URL, so restarting the RobotEyes server
never closes the screen. The desktop session is detected automatically (Wayland socket
in `/run/user/<uid>`, or X11 `:0`).

## One-time desktop install

If you want the Raspberry Pi to auto-start the backend and open the eyes on login:

```bash
cd RobotEyes_WEB
./start.sh --install
```

This creates:
- a user systemd service for the backend (and enables user lingering so it runs at boot)
- a desktop autostart entry that shows the saved kiosk choice at login

If the browser does not appear immediately after install, log out and log back in, or reboot once.

## Requirements

- Raspberry Pi with a desktop session
- Python 3
- Chromium or a Chromium-compatible browser for fullscreen kiosk mode
- internet access for pip the first time, or already installed dependencies in the venv

## How it works

### Backend

`app.py` starts FastAPI and keeps a running `RoboEyes` engine instance.

It uses:
- a background update loop
- a lock for safe state updates
- a WebSocket broadcast for live redraws

### Frontend

The browser page uses Canvas 2D and redraws the eyes based on the state received from the WebSocket.

### Kiosk mode

See [Kiosk display](#kiosk-display-eyes-home-assistant-or-nothing). Chromium runs with
`--kiosk`, no infobars, `--password-store=basic` (no keyring password prompt) and a
dedicated profile per target.

## Project structure

- `start.sh` = one script to run the app, switch the kiosk or install autostart
- `app.py` = FastAPI server
- `web/engine.py` = eye engine and command API
- `web/kiosk.py` = kiosk display manager (what the screen shows)
- `templates/` = HTML pages
- `static/` = Canvas renderer, CSS, JS
- `requirements.txt` = Python dependencies

## Available functions

The engine exposes the same commands through `/api/functions` and `/api/call`.

They are grouped by purpose:
- core
- geometry
- appearance
- mood
- timing
- effects
- actions
- movement

### Core

#### `begin(w, h, fps)`
Reinitializes the engine with a new screen size and frame rate.

Defaults:
- `w = 128`
- `h = 64`
- `fps = 50`

Use this if you want to reset the engine to a known base state.

### Geometry

These functions change the size and spacing of the eyes.

#### `set_width(left, right)`
Sets the width of the left and right eye.
Also updates the default width used by the engine.

#### `set_height(left, right)`
Sets the height of the left and right eye.
Also updates the default height used by the engine.

#### `set_border_radius(left, right)`
Changes the border radius of each eye.
Useful if you want rounder or more squared eyes.

#### `set_space_between(space)`
Sets the spacing between the two eyes.
Also updates the default spacing.

#### `set_left_size(w, h)`
Changes only the left eye size.

#### `set_right_size(w, h)`
Changes only the right eye size.

### Appearance

#### `set_eye_color(color)`
Changes the eye fill color used by the renderer.

Example:
- `#ffffff` = white
- `#00ff88` = green
- `#1a5fb4` = blue

### Mood

#### `set_mood(mood)`
Sets the emotional mood of the eyes.

Available values:
- `DEFAULT`
- `TIRED`
- `ANGRY`
- `HAPPY`

These are exposed in `/api/functions` as constants.

### Timing

These functions control automatic behavior over time.

#### `set_autoblinker(on, interval_s, variation_s)`
Enables or disables automatic blinking.

Parameters:
- `on` = true/false
- `interval_s` = base blink interval in seconds
- `variation_s` = random variation in seconds

#### `set_idle_mode(on, interval_s, variation_s)`
Enables or disables idle movement.
When active, the eyes randomly move positions after a delay.

Parameters:
- `on` = true/false
- `interval_s` = base idle interval in seconds
- `variation_s` = random variation in seconds

### Effects

#### `set_curiosity(on)`
Enables or disables the curiosity effect.
The engine can adjust the eye shape when it thinks the eyes are near the sides.

#### `set_cyclops(on)`
Enables or disables cyclops mode.

#### `set_h_flicker(on, amp)`
Enables horizontal flicker.

Parameters:
- `on` = true/false
- `amp` = flicker amplitude

#### `set_v_flicker(on, amp)`
Enables vertical flicker.

Parameters:
- `on` = true/false
- `amp` = flicker amplitude

#### `set_sweat(on)`
Turns the sweat effect on or off.

### Actions

These are direct eye actions.

#### `close(left, right)`
Closes the left eye, right eye, or both.

#### `open(left, right)`
Opens the left eye, right eye, or both.

#### `blink(left, right)`
Triggers a blink on the selected eye(s).

#### `anim_confused()`
Triggers the confused animation.

#### `anim_laugh()`
Triggers the laugh animation.

### Movement

#### `set_position(pos)`
Moves the eyes to a predefined direction.

Available values:
- `CENTER`
- `N`
- `NE`
- `E`
- `SE`
- `S`
- `SW`
- `W`
- `NW`

These constants are exposed in `/api/functions`.

#### `set_left_position(x, y)`
Sets the target position of the left eye directly.

#### `set_right_position(x, y)`
Sets the target position of the right eye directly.

## Constants

The API also exposes constants under `/api/functions`:

### Moods
- `DEFAULT`
- `TIRED`
- `ANGRY`
- `HAPPY`

### Positions
- `CENTER`
- `N`
- `NE`
- `E`
- `SE`
- `S`
- `SW`
- `W`
- `NW`

## API usage examples

### Read the current state

```bash
curl http://127.0.0.1:8000/api/state
```

### List available functions

```bash
curl http://127.0.0.1:8000/api/functions
```

### Call a function

Example: change the eye color.

```bash
curl -X POST http://127.0.0.1:8000/api/call \
  -H 'Content-Type: application/json' \
  -d '{"name":"set_eye_color","kwargs":{"color":"#00ff88"}}'
```

Example: move the eyes to the right.

```bash
curl -X POST http://127.0.0.1:8000/api/call \
  -H 'Content-Type: application/json' \
  -d '{"name":"set_position","args":[3]}'
```

## Autostart details

When you run:

```bash
./start.sh --install
```

it creates:
- `~/.config/systemd/user/roboteyes-web.service`
- `~/.config/autostart/roboteyes-web-kiosk.desktop`

The service keeps the backend alive.
The desktop autostart opens the fullscreen browser view.

## Disable autostart

```bash
./start.sh --uninstall
```

To keep the server but show nothing at boot, set **At startup** to `Nothing (desktop)`
on the config page instead.

## Troubleshooting

### The browser does not open

- confirm Chromium is installed: `sudo apt install chromium`
- check the status: `curl http://127.0.0.1:8000/api/kiosk` (`display_found` must be true;
  the Pi must be logged in to the desktop)
- run `./start.sh` manually and read the message it prints
- see the browser log: `journalctl --user -u roboteyes-kiosk`

### A "keyring password" window appears

Old versions opened Chromium without `--password-store=basic`. Update the repo and run
`./start.sh` again; you can click Cancel on that window.

### The server does not respond

Check if the backend is alive:

```bash
curl http://127.0.0.1:8000/api/state
```

If it fails, run:

```bash
./start.sh
```

### I want to stop the service

Use the disable command above, or simply close the browser if you started it manually.

## Notes

- Canvas 2D is used for rendering.
- The backend streams live state over WebSocket at `/ws`.
- The project is designed to run locally on the Raspberry Pi display.
