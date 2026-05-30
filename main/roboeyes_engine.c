#include "roboeyes_engine.h"

#include <string.h>
#include "esp_random.h"

static RoboEyes eyes;

static int rnd_range(int max) {
    if (max <= 0) return 0;
    return esp_random() % max;
}

static int tween(int current, int target) {
    return (current + target) / 2;
}

static int constraint_x(void) {
    return eyes.screen_w - eyes.eyeL_w - eyes.space - eyes.eyeR_w;
}

static int constraint_y(void) {
    return eyes.screen_h - eyes.eyeL_h_def;
}

const RoboEyes *roboeyes_get_state(void) {
    return &eyes;
}

void roboeyes_begin(int w, int h, int fps) {
    memset(&eyes, 0, sizeof(eyes));

    eyes.screen_w = w;
    eyes.screen_h = h;
    eyes.fps_ms = 1000 / fps;

    eyes.eyeL_w_def = 36;
    eyes.eyeR_w_def = 36;
    eyes.eyeL_h_def = 36;
    eyes.eyeR_h_def = 36;

    eyes.eyeL_w = 36;
    eyes.eyeR_w = 36;
    eyes.eyeL_h = 1;
    eyes.eyeR_h = 1;

    eyes.eyeL_w_next = 36;
    eyes.eyeR_w_next = 36;
    eyes.eyeL_h_next = 36;
    eyes.eyeR_h_next = 36;

    eyes.eyeL_r = 8;
    eyes.eyeR_r = 8;
    eyes.eyeL_r_next = 8;
    eyes.eyeR_r_next = 8;

    eyes.space_def = 10;
    eyes.space = 10;
    eyes.space_next = 10;

    eyes.eyeL_x = (w - 36 - 10 - 36) / 2;
    eyes.eyeL_y = (h - 36) / 2;
    eyes.eyeR_x = eyes.eyeL_x + 36 + 10;
    eyes.eyeR_y = eyes.eyeL_y;

    eyes.eyeL_x_next = eyes.eyeL_x;
    eyes.eyeL_y_next = eyes.eyeL_y;
    eyes.eyeR_x_next = eyes.eyeR_x;
    eyes.eyeR_y_next = eyes.eyeR_y;

    eyes.draw_eyeL_x = eyes.eyeL_x;
    eyes.draw_eyeL_y = eyes.eyeL_y;
    eyes.draw_eyeR_x = eyes.eyeR_x;
    eyes.draw_eyeR_y = eyes.eyeR_y;

    eyes.eyeL_open = true;
    eyes.eyeR_open = true;

    eyes.autoblinker = true;
    eyes.blink_interval_ms = 3000;
    eyes.blink_variation_ms = 2000;

    eyes.idle = true;
    eyes.idle_interval_ms = 2000;
    eyes.idle_variation_ms = 2000;
}

void roboeyes_set_width(int left, int right) {
    eyes.eyeL_w_next = left;
    eyes.eyeR_w_next = right;
    eyes.eyeL_w_def = left;
    eyes.eyeR_w_def = right;
}

void roboeyes_set_height(int left, int right) {
    eyes.eyeL_h_next = left;
    eyes.eyeR_h_next = right;
    eyes.eyeL_h_def = left;
    eyes.eyeR_h_def = right;
}

void roboeyes_set_border_radius(int left, int right) {
    eyes.eyeL_r_next = left;
    eyes.eyeR_r_next = right;
}

void roboeyes_set_space_between(int space) {
    eyes.space_next = space;
    eyes.space_def = space;
}

void roboeyes_set_mood(int mood) {
    eyes.tired = false;
    eyes.angry = false;
    eyes.happy = false;

    if (mood == ROBOEYES_TIRED) eyes.tired = true;
    else if (mood == ROBOEYES_ANGRY) eyes.angry = true;
    else if (mood == ROBOEYES_HAPPY) eyes.happy = true;
}

void roboeyes_set_curiosity(bool on) {
    eyes.curious = on;
}

void roboeyes_set_cyclops(bool on) {
    eyes.cyclops = on;
}

void roboeyes_set_autoblinker(bool on, int interval_s, int variation_s) {
    eyes.autoblinker = on;
    eyes.blink_interval_ms = interval_s * 1000;
    eyes.blink_variation_ms = variation_s * 1000;
}

void roboeyes_set_idle_mode(bool on, int interval_s, int variation_s) {
    eyes.idle = on;
    eyes.idle_interval_ms = interval_s * 1000;
    eyes.idle_variation_ms = variation_s * 1000;
}

void roboeyes_set_h_flicker(bool on, int amp) {
    eyes.h_flicker = on;
    eyes.h_flicker_amp = amp;
}

void roboeyes_set_v_flicker(bool on, int amp) {
    eyes.v_flicker = on;
    eyes.v_flicker_amp = amp;
}

void roboeyes_set_sweat(bool on) {
    eyes.sweat = on;
}

void roboeyes_close(bool left, bool right) {
    if (left) {
        eyes.eyeL_h_next = 1;
        eyes.eyeL_open = false;
    }
    if (right) {
        eyes.eyeR_h_next = 1;
        eyes.eyeR_open = false;
    }
}

void roboeyes_open(bool left, bool right) {
    if (left) eyes.eyeL_open = true;
    if (right) eyes.eyeR_open = true;
}

void roboeyes_blink(bool left, bool right) {
    roboeyes_close(left, right);
    roboeyes_open(left, right);
}

void roboeyes_anim_confused(void) {
    eyes.confused = true;
    eyes.confused_timer_ms = 500;
}

void roboeyes_anim_laugh(void) {
    eyes.laugh = true;
    eyes.laugh_timer_ms = 500;
}

void roboeyes_set_position(int pos) {
    int max_x = constraint_x();
    int max_y = constraint_y();

    switch (pos) {
        case ROBOEYES_N:  eyes.eyeL_x_next = max_x / 2; eyes.eyeL_y_next = 0; break;
        case ROBOEYES_NE: eyes.eyeL_x_next = max_x; eyes.eyeL_y_next = 0; break;
        case ROBOEYES_E:  eyes.eyeL_x_next = max_x; eyes.eyeL_y_next = max_y / 2; break;
        case ROBOEYES_SE: eyes.eyeL_x_next = max_x; eyes.eyeL_y_next = max_y; break;
        case ROBOEYES_S:  eyes.eyeL_x_next = max_x / 2; eyes.eyeL_y_next = max_y; break;
        case ROBOEYES_SW: eyes.eyeL_x_next = 0; eyes.eyeL_y_next = max_y; break;
        case ROBOEYES_W:  eyes.eyeL_x_next = 0; eyes.eyeL_y_next = max_y / 2; break;
        case ROBOEYES_NW: eyes.eyeL_x_next = 0; eyes.eyeL_y_next = 0; break;
        default:          eyes.eyeL_x_next = max_x / 2; eyes.eyeL_y_next = max_y / 2; break;
    }
}

void roboeyes_set_left_size(int w, int h) {
    eyes.eyeL_w_next = w;
    eyes.eyeL_h_next = h;
}

void roboeyes_set_right_size(int w, int h) {
    eyes.eyeR_w_next = w;
    eyes.eyeR_h_next = h;
}

void roboeyes_set_left_position(int x, int y) {
    eyes.eyeL_x_next = x;
    eyes.eyeL_y_next = y;
}

void roboeyes_set_right_position(int x, int y) {
    eyes.eyeR_x_next = x;
    eyes.eyeR_y_next = y;
}

void roboeyes_update(int dt_ms) {
    eyes.blink_timer_ms += dt_ms;
    eyes.idle_timer_ms += dt_ms;

    if (eyes.autoblinker) {
        int target = eyes.blink_interval_ms + rnd_range(eyes.blink_variation_ms + 1);
        if (eyes.blink_timer_ms >= target) {
            roboeyes_blink(true, true);
            eyes.blink_timer_ms = 0;
        }
    }

    if (eyes.idle) {
        int target = eyes.idle_interval_ms + rnd_range(eyes.idle_variation_ms + 1);
        if (eyes.idle_timer_ms >= target) {
            roboeyes_set_position(rnd_range(9));
            eyes.idle_timer_ms = 0;
        }
    }

    if (eyes.confused) {
        roboeyes_set_h_flicker(true, 8);
        eyes.confused_timer_ms -= dt_ms;
        if (eyes.confused_timer_ms <= 0) {
            roboeyes_set_h_flicker(false, 0);
            eyes.confused = false;
        }
    }

    if (eyes.laugh) {
        roboeyes_set_v_flicker(true, 5);
        eyes.laugh_timer_ms -= dt_ms;
        if (eyes.laugh_timer_ms <= 0) {
            roboeyes_set_v_flicker(false, 0);
            eyes.laugh = false;
        }
    }

    int l_h_offset = 0;
    int r_h_offset = 0;

    if (eyes.curious) {
        if (eyes.eyeL_x_next <= 10) l_h_offset = 8;
        if (eyes.eyeR_x_next >= eyes.screen_w - eyes.eyeR_w - 10) r_h_offset = 8;
    }

    eyes.eyeL_h = tween(eyes.eyeL_h, eyes.eyeL_h_next + l_h_offset);
    eyes.eyeR_h = tween(eyes.eyeR_h, eyes.eyeR_h_next + r_h_offset);

    if (eyes.eyeL_open && eyes.eyeL_h <= 2 + l_h_offset) eyes.eyeL_h_next = eyes.eyeL_h_def;
    if (eyes.eyeR_open && eyes.eyeR_h <= 2 + r_h_offset) eyes.eyeR_h_next = eyes.eyeR_h_def;

    eyes.eyeL_w = tween(eyes.eyeL_w, eyes.eyeL_w_next);
    eyes.eyeR_w = tween(eyes.eyeR_w, eyes.eyeR_w_next);
    eyes.space = tween(eyes.space, eyes.space_next);

    eyes.eyeL_x = tween(eyes.eyeL_x, eyes.eyeL_x_next);
    eyes.eyeL_y = tween(eyes.eyeL_y, eyes.eyeL_y_next);

    if (!eyes.cyclops) {
        eyes.eyeR_x_next = eyes.eyeL_x_next + eyes.eyeL_w + eyes.space;
        eyes.eyeR_y_next = eyes.eyeL_y_next;
    }

    eyes.eyeR_x = tween(eyes.eyeR_x, eyes.eyeR_x_next);
    eyes.eyeR_y = tween(eyes.eyeR_y, eyes.eyeR_y_next);

    eyes.eyeL_r = tween(eyes.eyeL_r, eyes.eyeL_r_next);
    eyes.eyeR_r = tween(eyes.eyeR_r, eyes.eyeR_r_next);

    int lx = eyes.eyeL_x;
    int ly = eyes.eyeL_y;
    int rx = eyes.eyeR_x;
    int ry = eyes.eyeR_y;

    if (eyes.h_flicker) {
        int amp = eyes.h_flicker_alt ? eyes.h_flicker_amp : -eyes.h_flicker_amp;
        lx += amp;
        rx += amp;
        eyes.h_flicker_alt = !eyes.h_flicker_alt;
    }

    if (eyes.v_flicker) {
        int amp = eyes.v_flicker_alt ? eyes.v_flicker_amp : -eyes.v_flicker_amp;
        ly += amp;
        ry += amp;
        eyes.v_flicker_alt = !eyes.v_flicker_alt;
    }

    eyes.draw_eyeL_x = lx;
    eyes.draw_eyeL_y = ly;
    eyes.draw_eyeR_x = rx;
    eyes.draw_eyeR_y = ry;
}
