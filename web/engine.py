from __future__ import annotations

from dataclasses import asdict, dataclass
from random import randint
from typing import Any, Dict, List


ROBOEYES_DEFAULT = 0
ROBOEYES_TIRED = 1
ROBOEYES_ANGRY = 2
ROBOEYES_HAPPY = 3

ROBOEYES_CENTER = 0
ROBOEYES_N = 1
ROBOEYES_NE = 2
ROBOEYES_E = 3
ROBOEYES_SE = 4
ROBOEYES_S = 5
ROBOEYES_SW = 6
ROBOEYES_W = 7
ROBOEYES_NW = 8

ENGINE_CONSTANTS = {
    "moods": {
        "DEFAULT": ROBOEYES_DEFAULT,
        "TIRED": ROBOEYES_TIRED,
        "ANGRY": ROBOEYES_ANGRY,
        "HAPPY": ROBOEYES_HAPPY,
    },
    "positions": {
        "CENTER": ROBOEYES_CENTER,
        "N": ROBOEYES_N,
        "NE": ROBOEYES_NE,
        "E": ROBOEYES_E,
        "SE": ROBOEYES_SE,
        "S": ROBOEYES_S,
        "SW": ROBOEYES_SW,
        "W": ROBOEYES_W,
        "NW": ROBOEYES_NW,
    },
}

ENGINE_FUNCTIONS: List[Dict[str, Any]] = [
    {
        "name": "begin",
        "label": "begin",
        "group": "core",
        "description": "Reinitialize the engine.",
        "params": [
            {"name": "w", "type": "int", "default": 128},
            {"name": "h", "type": "int", "default": 64},
            {"name": "fps", "type": "int", "default": 50},
        ],
    },
    {
        "name": "set_width",
        "label": "set_width",
        "group": "geometry",
        "params": [
            {"name": "left", "type": "int", "default": 36},
            {"name": "right", "type": "int", "default": 36},
        ],
    },
    {
        "name": "set_height",
        "label": "set_height",
        "group": "geometry",
        "params": [
            {"name": "left", "type": "int", "default": 36},
            {"name": "right", "type": "int", "default": 36},
        ],
    },
    {
        "name": "set_border_radius",
        "label": "set_border_radius",
        "group": "geometry",
        "params": [
            {"name": "left", "type": "int", "default": 8},
            {"name": "right", "type": "int", "default": 8},
        ],
    },
    {
        "name": "set_space_between",
        "label": "set_space_between",
        "group": "geometry",
        "params": [{"name": "space", "type": "int", "default": 10}],
    },
    {
        "name": "set_eye_color",
        "label": "set_eye_color",
        "group": "appearance",
        "description": "Change the eye fill color used by the renderer.",
        "params": [
            {"name": "color", "type": "color", "default": "#ffffff"},
        ],
    },
    {
        "name": "set_mood",
        "label": "set_mood",
        "group": "mood",
        "params": [
            {
                "name": "mood",
                "type": "enum",
                "default": ROBOEYES_DEFAULT,
                "options": [
                    {"label": "DEFAULT", "value": ROBOEYES_DEFAULT},
                    {"label": "TIRED", "value": ROBOEYES_TIRED},
                    {"label": "ANGRY", "value": ROBOEYES_ANGRY},
                    {"label": "HAPPY", "value": ROBOEYES_HAPPY},
                ],
            }
        ],
    },
    {
        "name": "set_curiosity",
        "label": "set_curiosity",
        "group": "effects",
        "params": [{"name": "on", "type": "bool", "default": True}],
    },
    {
        "name": "set_cyclops",
        "label": "set_cyclops",
        "group": "effects",
        "params": [{"name": "on", "type": "bool", "default": False}],
    },
    {
        "name": "set_autoblinker",
        "label": "set_autoblinker",
        "group": "timing",
        "params": [
            {"name": "on", "type": "bool", "default": True},
            {"name": "interval_s", "type": "int", "default": 3},
            {"name": "variation_s", "type": "int", "default": 2},
        ],
    },
    {
        "name": "set_idle_mode",
        "label": "set_idle_mode",
        "group": "timing",
        "params": [
            {"name": "on", "type": "bool", "default": True},
            {"name": "interval_s", "type": "int", "default": 2},
            {"name": "variation_s", "type": "int", "default": 2},
        ],
    },
    {
        "name": "set_h_flicker",
        "label": "set_h_flicker",
        "group": "effects",
        "params": [
            {"name": "on", "type": "bool", "default": False},
            {"name": "amp", "type": "int", "default": 0},
        ],
    },
    {
        "name": "set_v_flicker",
        "label": "set_v_flicker",
        "group": "effects",
        "params": [
            {"name": "on", "type": "bool", "default": False},
            {"name": "amp", "type": "int", "default": 0},
        ],
    },
    {
        "name": "set_sweat",
        "label": "set_sweat",
        "group": "effects",
        "params": [{"name": "on", "type": "bool", "default": False}],
    },
    {
        "name": "close",
        "label": "close",
        "group": "actions",
        "params": [
            {"name": "left", "type": "bool", "default": True},
            {"name": "right", "type": "bool", "default": True},
        ],
    },
    {
        "name": "open",
        "label": "open",
        "group": "actions",
        "params": [
            {"name": "left", "type": "bool", "default": True},
            {"name": "right", "type": "bool", "default": True},
        ],
    },
    {
        "name": "blink",
        "label": "blink",
        "group": "actions",
        "params": [
            {"name": "left", "type": "bool", "default": True},
            {"name": "right", "type": "bool", "default": True},
        ],
    },
    {
        "name": "anim_confused",
        "label": "anim_confused",
        "group": "actions",
        "params": [],
    },
    {
        "name": "anim_laugh",
        "label": "anim_laugh",
        "group": "actions",
        "params": [],
    },
    {
        "name": "set_position",
        "label": "set_position",
        "group": "movement",
        "params": [
            {
                "name": "pos",
                "type": "enum",
                "default": ROBOEYES_CENTER,
                "options": [
                    {"label": "CENTER", "value": ROBOEYES_CENTER},
                    {"label": "N", "value": ROBOEYES_N},
                    {"label": "NE", "value": ROBOEYES_NE},
                    {"label": "E", "value": ROBOEYES_E},
                    {"label": "SE", "value": ROBOEYES_SE},
                    {"label": "S", "value": ROBOEYES_S},
                    {"label": "SW", "value": ROBOEYES_SW},
                    {"label": "W", "value": ROBOEYES_W},
                    {"label": "NW", "value": ROBOEYES_NW},
                ],
            }
        ],
    },
    {
        "name": "set_left_size",
        "label": "set_left_size",
        "group": "geometry",
        "params": [
            {"name": "w", "type": "int", "default": 36},
            {"name": "h", "type": "int", "default": 36},
        ],
    },
    {
        "name": "set_right_size",
        "label": "set_right_size",
        "group": "geometry",
        "params": [
            {"name": "w", "type": "int", "default": 36},
            {"name": "h", "type": "int", "default": 36},
        ],
    },
    {
        "name": "set_left_position",
        "label": "set_left_position",
        "group": "movement",
        "params": [
            {"name": "x", "type": "int", "default": 0},
            {"name": "y", "type": "int", "default": 0},
        ],
    },
    {
        "name": "set_right_position",
        "label": "set_right_position",
        "group": "movement",
        "params": [
            {"name": "x", "type": "int", "default": 0},
            {"name": "y", "type": "int", "default": 0},
        ],
    },
]


@dataclass
class RoboEyes:
    width: int
    height: int
    fps: int

    eyeL_w_def: int = 36
    eyeR_w_def: int = 36
    eyeL_h_def: int = 36
    eyeR_h_def: int = 36
    eyeL_w: int = 36
    eyeR_w: int = 36
    eyeL_h: int = 1
    eyeR_h: int = 1
    eyeL_w_next: int = 36
    eyeR_w_next: int = 36
    eyeL_h_next: int = 36
    eyeR_h_next: int = 36
    eyeL_r: int = 8
    eyeR_r: int = 8
    eyeL_r_next: int = 8
    eyeR_r_next: int = 8
    space_def: int = 10
    space: int = 10
    space_next: int = 10
    eye_color: str = "#ffffff"
    eyeL_x: int = 0
    eyeL_y: int = 0
    eyeR_x: int = 0
    eyeR_y: int = 0
    eyeL_x_next: int = 0
    eyeL_y_next: int = 0
    eyeR_x_next: int = 0
    eyeR_y_next: int = 0
    draw_eyeL_x: int = 0
    draw_eyeL_y: int = 0
    draw_eyeR_x: int = 0
    draw_eyeR_y: int = 0
    eyeL_open: bool = True
    eyeR_open: bool = True
    tired: bool = False
    angry: bool = False
    happy: bool = False
    curious: bool = False
    cyclops: bool = False
    autoblinker: bool = True
    blink_interval_ms: int = 3000
    blink_variation_ms: int = 2000
    blink_timer_ms: int = 0
    idle: bool = True
    idle_interval_ms: int = 2000
    idle_variation_ms: int = 2000
    idle_timer_ms: int = 0
    h_flicker: bool = False
    h_flicker_alt: bool = False
    h_flicker_amp: int = 0
    v_flicker: bool = False
    v_flicker_alt: bool = False
    v_flicker_amp: int = 0
    confused: bool = False
    confused_timer_ms: int = 0
    laugh: bool = False
    laugh_timer_ms: int = 0
    eyelid_tired: int = 0
    eyelid_angry: int = 0
    eyelid_happy: int = 0
    sweat: bool = False

    def __post_init__(self) -> None:
        self.begin(self.width, self.height, self.fps)

    def begin(self, w: int, h: int, fps: int) -> None:
        self.width = w
        self.height = h
        self.fps = fps

        self.eyeL_w_def = 36
        self.eyeR_w_def = 36
        self.eyeL_h_def = 36
        self.eyeR_h_def = 36

        self.eyeL_w = 36
        self.eyeR_w = 36
        self.eyeL_h = 1
        self.eyeR_h = 1

        self.eyeL_w_next = 36
        self.eyeR_w_next = 36
        self.eyeL_h_next = 36
        self.eyeR_h_next = 36

        self.eyeL_r = 8
        self.eyeR_r = 8
        self.eyeL_r_next = 8
        self.eyeR_r_next = 8

        self.space_def = 10
        self.space = 10
        self.space_next = 10
        self.eye_color = "#ffffff"

        self.eyeL_x = (w - 36 - 10 - 36) // 2
        self.eyeL_y = (h - 36) // 2
        self.eyeR_x = self.eyeL_x + 36 + 10
        self.eyeR_y = self.eyeL_y

        self.eyeL_x_next = self.eyeL_x
        self.eyeL_y_next = self.eyeL_y
        self.eyeR_x_next = self.eyeR_x
        self.eyeR_y_next = self.eyeR_y

        self.draw_eyeL_x = self.eyeL_x
        self.draw_eyeL_y = self.eyeL_y
        self.draw_eyeR_x = self.eyeR_x
        self.draw_eyeR_y = self.eyeR_y

        self.eyeL_open = True
        self.eyeR_open = True
        self.tired = False
        self.angry = False
        self.happy = False
        self.curious = False
        self.cyclops = False
        self.autoblinker = True
        self.blink_interval_ms = 3000
        self.blink_variation_ms = 2000
        self.blink_timer_ms = 0
        self.idle = True
        self.idle_interval_ms = 2000
        self.idle_variation_ms = 2000
        self.idle_timer_ms = 0
        self.h_flicker = False
        self.h_flicker_alt = False
        self.h_flicker_amp = 0
        self.v_flicker = False
        self.v_flicker_alt = False
        self.v_flicker_amp = 0
        self.confused = False
        self.confused_timer_ms = 0
        self.laugh = False
        self.laugh_timer_ms = 0
        self.eyelid_tired = 0
        self.eyelid_angry = 0
        self.eyelid_happy = 0
        self.sweat = False

    def set_width(self, left: int, right: int) -> None:
        self.eyeL_w_next = left
        self.eyeR_w_next = right
        self.eyeL_w_def = left
        self.eyeR_w_def = right

    def set_height(self, left: int, right: int) -> None:
        self.eyeL_h_next = left
        self.eyeR_h_next = right
        self.eyeL_h_def = left
        self.eyeR_h_def = right

    def set_border_radius(self, left: int, right: int) -> None:
        self.eyeL_r_next = left
        self.eyeR_r_next = right

    def set_space_between(self, space: int) -> None:
        self.space_next = space
        self.space_def = space

    def set_eye_color(self, color: str) -> None:
        self.eye_color = color

    def set_mood(self, mood: int) -> None:
        self.tired = mood == ROBOEYES_TIRED
        self.angry = mood == ROBOEYES_ANGRY
        self.happy = mood == ROBOEYES_HAPPY

    def set_curiosity(self, on: bool) -> None:
        self.curious = on

    def set_cyclops(self, on: bool) -> None:
        self.cyclops = on

    def set_autoblinker(self, on: bool, interval_s: int, variation_s: int) -> None:
        self.autoblinker = on
        self.blink_interval_ms = interval_s * 1000
        self.blink_variation_ms = variation_s * 1000

    def set_idle_mode(self, on: bool, interval_s: int, variation_s: int) -> None:
        self.idle = on
        self.idle_interval_ms = interval_s * 1000
        self.idle_variation_ms = variation_s * 1000

    def set_h_flicker(self, on: bool, amp: int) -> None:
        self.h_flicker = on
        self.h_flicker_amp = amp

    def set_v_flicker(self, on: bool, amp: int) -> None:
        self.v_flicker = on
        self.v_flicker_amp = amp

    def set_sweat(self, on: bool) -> None:
        self.sweat = on

    def close(self, left: bool, right: bool) -> None:
        if left:
            self.eyeL_h_next = 1
            self.eyeL_open = False
        if right:
            self.eyeR_h_next = 1
            self.eyeR_open = False

    def open(self, left: bool, right: bool) -> None:
        if left:
            self.eyeL_open = True
        if right:
            self.eyeR_open = True

    def blink(self, left: bool, right: bool) -> None:
        self.close(left, right)
        self.open(left, right)

    def anim_confused(self) -> None:
        self.confused = True
        self.confused_timer_ms = 500

    def anim_laugh(self) -> None:
        self.laugh = True
        self.laugh_timer_ms = 500

    def _constraint_x(self) -> int:
        return self.width - self.eyeL_w - self.space - self.eyeR_w

    def _constraint_y(self) -> int:
        return self.height - self.eyeL_h_def

    def set_position(self, pos: int) -> None:
        max_x = self._constraint_x()
        max_y = self._constraint_y()
        if pos == ROBOEYES_N:
            self.eyeL_x_next, self.eyeL_y_next = max_x // 2, 0
        elif pos == ROBOEYES_NE:
            self.eyeL_x_next, self.eyeL_y_next = max_x, 0
        elif pos == ROBOEYES_E:
            self.eyeL_x_next, self.eyeL_y_next = max_x, max_y // 2
        elif pos == ROBOEYES_SE:
            self.eyeL_x_next, self.eyeL_y_next = max_x, max_y
        elif pos == ROBOEYES_S:
            self.eyeL_x_next, self.eyeL_y_next = max_x // 2, max_y
        elif pos == ROBOEYES_SW:
            self.eyeL_x_next, self.eyeL_y_next = 0, max_y
        elif pos == ROBOEYES_W:
            self.eyeL_x_next, self.eyeL_y_next = 0, max_y // 2
        elif pos == ROBOEYES_NW:
            self.eyeL_x_next, self.eyeL_y_next = 0, 0
        else:
            self.eyeL_x_next, self.eyeL_y_next = max_x // 2, max_y // 2

    def set_left_size(self, w: int, h: int) -> None:
        self.eyeL_w_next = w
        self.eyeL_h_next = h

    def set_right_size(self, w: int, h: int) -> None:
        self.eyeR_w_next = w
        self.eyeR_h_next = h

    def set_left_position(self, x: int, y: int) -> None:
        self.eyeL_x_next = x
        self.eyeL_y_next = y

    def set_right_position(self, x: int, y: int) -> None:
        self.eyeR_x_next = x
        self.eyeR_y_next = y

    @staticmethod
    def _tween(current: int, target: int) -> int:
        return (current + target) // 2

    def update(self, dt_ms: int) -> None:
        self.blink_timer_ms += dt_ms
        self.idle_timer_ms += dt_ms

        if self.autoblinker:
            target = self.blink_interval_ms + randint(0, self.blink_variation_ms)
            if self.blink_timer_ms >= target:
                self.blink(True, True)
                self.blink_timer_ms = 0

        if self.idle:
            target = self.idle_interval_ms + randint(0, self.idle_variation_ms)
            if self.idle_timer_ms >= target:
                self.set_position(randint(0, 8))
                self.idle_timer_ms = 0

        if self.confused:
            self.set_h_flicker(True, 8)
            self.confused_timer_ms -= dt_ms
            if self.confused_timer_ms <= 0:
                self.set_h_flicker(False, 0)
                self.confused = False

        if self.laugh:
            self.set_v_flicker(True, 5)
            self.laugh_timer_ms -= dt_ms
            if self.laugh_timer_ms <= 0:
                self.set_v_flicker(False, 0)
                self.laugh = False

        l_h_offset = 0
        r_h_offset = 0
        if self.curious:
            if self.eyeL_x_next <= 10:
                l_h_offset = 8
            if self.eyeR_x_next >= self.width - self.eyeR_w - 10:
                r_h_offset = 8

        self.eyeL_h = self._tween(self.eyeL_h, self.eyeL_h_next + l_h_offset)
        self.eyeR_h = self._tween(self.eyeR_h, self.eyeR_h_next + r_h_offset)

        if self.eyeL_open and self.eyeL_h <= 2 + l_h_offset:
            self.eyeL_h_next = self.eyeL_h_def
        if self.eyeR_open and self.eyeR_h <= 2 + r_h_offset:
            self.eyeR_h_next = self.eyeR_h_def

        self.eyeL_w = self._tween(self.eyeL_w, self.eyeL_w_next)
        self.eyeR_w = self._tween(self.eyeR_w, self.eyeR_w_next)
        self.space = self._tween(self.space, self.space_next)

        self.eyeL_x = self._tween(self.eyeL_x, self.eyeL_x_next)
        self.eyeL_y = self._tween(self.eyeL_y, self.eyeL_y_next)

        if not self.cyclops:
            self.eyeR_x_next = self.eyeL_x_next + self.eyeL_w + self.space
            self.eyeR_y_next = self.eyeL_y_next

        self.eyeR_x = self._tween(self.eyeR_x, self.eyeR_x_next)
        self.eyeR_y = self._tween(self.eyeR_y, self.eyeR_y_next)

        self.eyeL_r = self._tween(self.eyeL_r, self.eyeL_r_next)
        self.eyeR_r = self._tween(self.eyeR_r, self.eyeR_r_next)

        lx, ly = self.eyeL_x, self.eyeL_y
        rx, ry = self.eyeR_x, self.eyeR_y

        if self.h_flicker:
            amp = self.h_flicker_amp if self.h_flicker_alt else -self.h_flicker_amp
            lx += amp
            rx += amp
            self.h_flicker_alt = not self.h_flicker_alt

        if self.v_flicker:
            amp = self.v_flicker_amp if self.v_flicker_alt else -self.v_flicker_amp
            ly += amp
            ry += amp
            self.v_flicker_alt = not self.v_flicker_alt

        self.draw_eyeL_x = lx
        self.draw_eyeL_y = ly
        self.draw_eyeR_x = rx
        self.draw_eyeR_y = ry

    def apply(self, name: str, *args: Any, **kwargs: Any) -> Any:
        if not hasattr(self, name):
            raise ValueError(f"Unknown RoboEyes function: {name}")
        fn = getattr(self, name)
        if not callable(fn):
            raise ValueError(f"Attribute is not callable: {name}")
        return fn(*args, **kwargs)

    def snapshot(self) -> Dict[str, object]:
        payload = asdict(self)
        payload.update(
            {
                "screen_w": self.width,
                "screen_h": self.height,
                "fps_ms": int(1000 / self.fps) if self.fps else 0,
            }
        )
        return payload
