#pragma once

#include <stdbool.h>

#define ROBOEYES_DEFAULT 0
#define ROBOEYES_TIRED   1
#define ROBOEYES_ANGRY   2
#define ROBOEYES_HAPPY   3

#define ROBOEYES_CENTER  0
#define ROBOEYES_N       1
#define ROBOEYES_NE      2
#define ROBOEYES_E       3
#define ROBOEYES_SE      4
#define ROBOEYES_S       5
#define ROBOEYES_SW      6
#define ROBOEYES_W       7
#define ROBOEYES_NW      8

typedef struct {
    int screen_w;
    int screen_h;
    int fps_ms;

    int eyeL_w_def, eyeR_w_def;
    int eyeL_h_def, eyeR_h_def;
    int eyeL_w, eyeR_w;
    int eyeL_h, eyeR_h;
    int eyeL_w_next, eyeR_w_next;
    int eyeL_h_next, eyeR_h_next;

    int eyeL_r, eyeR_r;
    int eyeL_r_next, eyeR_r_next;

    int space_def;
    int space;
    int space_next;

    int eyeL_x, eyeL_y;
    int eyeR_x, eyeR_y;
    int eyeL_x_next, eyeL_y_next;
    int eyeR_x_next, eyeR_y_next;

    int draw_eyeL_x, draw_eyeL_y;
    int draw_eyeR_x, draw_eyeR_y;

    bool eyeL_open;
    bool eyeR_open;

    bool tired;
    bool angry;
    bool happy;
    bool curious;
    bool cyclops;

    bool autoblinker;
    int blink_interval_ms;
    int blink_variation_ms;
    int blink_timer_ms;

    bool idle;
    int idle_interval_ms;
    int idle_variation_ms;
    int idle_timer_ms;

    bool h_flicker;
    bool h_flicker_alt;
    int h_flicker_amp;

    bool v_flicker;
    bool v_flicker_alt;
    int v_flicker_amp;

    bool confused;
    int confused_timer_ms;
    bool laugh;
    int laugh_timer_ms;

    int eyelid_tired;
    int eyelid_angry;
    int eyelid_happy;

    bool sweat;
} RoboEyes;

void roboeyes_begin(int w, int h, int fps);
void roboeyes_set_width(int left, int right);
void roboeyes_set_height(int left, int right);
void roboeyes_set_border_radius(int left, int right);
void roboeyes_set_space_between(int space);
void roboeyes_set_mood(int mood);
void roboeyes_set_curiosity(bool on);
void roboeyes_set_cyclops(bool on);
void roboeyes_set_autoblinker(bool on, int interval_s, int variation_s);
void roboeyes_set_idle_mode(bool on, int interval_s, int variation_s);
void roboeyes_set_h_flicker(bool on, int amp);
void roboeyes_set_v_flicker(bool on, int amp);
void roboeyes_set_sweat(bool on);
void roboeyes_close(bool left, bool right);
void roboeyes_open(bool left, bool right);
void roboeyes_blink(bool left, bool right);
void roboeyes_anim_confused(void);
void roboeyes_anim_laugh(void);
void roboeyes_set_position(int pos);
void roboeyes_set_left_size(int w, int h);
void roboeyes_set_right_size(int w, int h);
void roboeyes_set_left_position(int x, int y);
void roboeyes_set_right_position(int x, int y);
void roboeyes_update(int dt_ms);
const RoboEyes *roboeyes_get_state(void);
