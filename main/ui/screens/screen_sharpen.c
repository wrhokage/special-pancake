#include "screen_sharpen.h"

static sharpen_back_cb_t g_back = NULL;
static lv_obj_t *lbl_state;

static bool knife_running = false;   // UI only for now
static bool stone1_on = false;
static bool stone2_on = false;

static void back_btn_cb(lv_event_t *e)
{
    (void)e;
    knife_running = false;
    stone1_on = false;
    stone2_on = false;
    if (g_back) g_back();
}

static void update_state(void)
{
    if (!lbl_state) return;

    if (!knife_running) {
        lv_label_set_text(lbl_state, "Knife: OFF   Stones: OFF");
        return;
    }

    if (stone1_on && stone2_on) lv_label_set_text(lbl_state, "Knife: ON   Stones: 1+2 ON");
    else if (stone1_on)         lv_label_set_text(lbl_state, "Knife: ON   Stone: 1 ON");
    else if (stone2_on)         lv_label_set_text(lbl_state, "Knife: ON   Stone: 2 ON");
    else                        lv_label_set_text(lbl_state, "Knife: ON   Stones: OFF");
}

/* Hold-to-run behavior (OEM style) */
static void hold_knife_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);

    if (code == LV_EVENT_PRESSED) {
        knife_running = true;
    } else if (code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST) {
        knife_running = false;
        stone1_on = false;
        stone2_on = false;
    }
    update_state();
}

static void hold_stone1_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);

    if (code == LV_EVENT_PRESSED) {
        if (knife_running) stone1_on = true;
    } else if (code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST) {
        stone1_on = false;
    }
    update_state();
}

static void hold_stone2_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);

    if (code == LV_EVENT_PRESSED) {
        if (knife_running) stone2_on = true;
    } else if (code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST) {
        stone2_on = false;
    }
    update_state();
}

void screen_sharpen_show(sharpen_back_cb_t back_cb)
{
    g_back = back_cb;

    lv_obj_t *scr = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(scr, lv_color_hex(0x0B0F14), 0);
    lv_scr_load(scr);

    lv_obj_t *title = lv_label_create(scr);
    lv_label_set_text(title, "SERVICE: KNIFE SHARPEN");
    lv_obj_set_style_text_color(title, lv_color_hex(0xE6EEF7), 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_26, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 20);

    // Back
    lv_obj_t *btn_back = lv_btn_create(scr);
    lv_obj_set_size(btn_back, 120, 55);
    lv_obj_align(btn_back, LV_ALIGN_TOP_LEFT, 20, 15);
    lv_obj_set_style_radius(btn_back, 14, 0);
    lv_obj_set_style_bg_color(btn_back, lv_color_hex(0x18212C), 0);
    lv_obj_add_event_cb(btn_back, back_btn_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *lblb = lv_label_create(btn_back);
    lv_label_set_text(lblb, "BACK");
    lv_obj_center(lblb);

    // Instructions (factory-ish)
    lv_obj_t *inst = lv_label_create(scr);
    lv_label_set_text(inst,
        "1) Ensure product removed. Guard closed.\n"
        "2) Hold KNIFE RUN to spin blade.\n"
        "3) While holding KNIFE RUN, hold STONE 1 for 2-4s.\n"
        "4) Then hold STONE 2 for 1-2s.\n"
        "Release buttons to stop.\n"
        "NOTE: UI-only now. GPIO later.");
    lv_obj_set_style_text_color(inst, lv_color_hex(0x8FA3B8), 0);
    lv_obj_align(inst, LV_ALIGN_TOP_LEFT, 20, 95);

    // State line
    lbl_state = lv_label_create(scr);
    lv_label_set_text(lbl_state, "Knife: OFF   Stones: OFF");
    lv_obj_set_style_text_color(lbl_state, lv_color_hex(0xE6EEF7), 0);
    lv_obj_align(lbl_state, LV_ALIGN_TOP_LEFT, 20, 220);

    // Big hold buttons
    lv_obj_t *btn_knife = lv_btn_create(scr);
    lv_obj_set_size(btn_knife, 320, 140);
    lv_obj_align(btn_knife, LV_ALIGN_BOTTOM_LEFT, 20, -30);
    lv_obj_set_style_radius(btn_knife, 22, 0);
    lv_obj_set_style_bg_color(btn_knife, lv_color_hex(0x2ECC71), 0);
    lv_obj_add_event_cb(btn_knife, hold_knife_cb, LV_EVENT_PRESSED, NULL);
    lv_obj_add_event_cb(btn_knife, hold_knife_cb, LV_EVENT_RELEASED, NULL);
    lv_obj_add_event_cb(btn_knife, hold_knife_cb, LV_EVENT_PRESS_LOST, NULL);

    lv_obj_t *lk = lv_label_create(btn_knife);
    lv_label_set_text(lk, "HOLD\nKNIFE RUN");
    lv_obj_set_style_text_font(lk, &lv_font_montserrat_26, 0);
    lv_obj_center(lk);

    lv_obj_t *btn_s1 = lv_btn_create(scr);
    lv_obj_set_size(btn_s1, 300, 140);
    lv_obj_align(btn_s1, LV_ALIGN_BOTTOM_MID, 0, -30);
    lv_obj_set_style_radius(btn_s1, 22, 0);
    lv_obj_set_style_bg_color(btn_s1, lv_color_hex(0x2BA6FF), 0);
    lv_obj_add_event_cb(btn_s1, hold_stone1_cb, LV_EVENT_PRESSED, NULL);
    lv_obj_add_event_cb(btn_s1, hold_stone1_cb, LV_EVENT_RELEASED, NULL);
    lv_obj_add_event_cb(btn_s1, hold_stone1_cb, LV_EVENT_PRESS_LOST, NULL);

    lv_obj_t *ls1 = lv_label_create(btn_s1);
    lv_label_set_text(ls1, "HOLD\nSTONE 1");
    lv_obj_set_style_text_font(ls1, &lv_font_montserrat_26, 0);
    lv_obj_center(ls1);

    lv_obj_t *btn_s2 = lv_btn_create(scr);
    lv_obj_set_size(btn_s2, 300, 140);
    lv_obj_align(btn_s2, LV_ALIGN_BOTTOM_RIGHT, -20, -30);
    lv_obj_set_style_radius(btn_s2, 22, 0);
    lv_obj_set_style_bg_color(btn_s2, lv_color_hex(0x9B59B6), 0);
    lv_obj_add_event_cb(btn_s2, hold_stone2_cb, LV_EVENT_PRESSED, NULL);
    lv_obj_add_event_cb(btn_s2, hold_stone2_cb, LV_EVENT_RELEASED, NULL);
    lv_obj_add_event_cb(btn_s2, hold_stone2_cb, LV_EVENT_PRESS_LOST, NULL);

    lv_obj_t *ls2 = lv_label_create(btn_s2);
    lv_label_set_text(ls2, "HOLD\nSTONE 2");
    lv_obj_set_style_text_font(ls2, &lv_font_montserrat_26, 0);
    lv_obj_center(ls2);

    update_state();
}
