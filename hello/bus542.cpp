#include "bus542.h"

#include <stdio.h>
#include <string.h>

#include "dashboard.h"

bool bus542_match(const char *type)
{
    return type != nullptr && strcmp(type, "bus542") == 0;
}

void bus542_load(JsonVariant data, Bus542State &out)
{
    out.count = 0;
    JsonArray arrivals = data["arrivals"].as<JsonArray>();
    for (JsonObject item : arrivals) {
        if (out.count >= BUS542_MAX_ARRIVALS) {
            break;
        }
        Bus542Arrival &dst = out.arrivals[out.count];
        dst.eta_epoch_s = item["eta_epoch_s"].as<long>();
        dst.live = item["live"] | false;
        out.count++;
    }

    for (uint8_t i = 1; i < out.count; i++) {
        Bus542Arrival key = out.arrivals[i];
        int j = i;
        while (j > 0 && out.arrivals[j - 1].eta_epoch_s > key.eta_epoch_s) {
            out.arrivals[j] = out.arrivals[j - 1];
            j--;
        }
        out.arrivals[j] = key;
    }
}

static lv_color_t line_color(bool stale, bool live)
{
    if (stale) {
        return lv_color_hex(0x777777);
    }
    if (live) {
        return lv_color_hex(0xD6FF4A);
    }
    return lv_color_white();
}

static void add_line(lv_obj_t *parent, const char *text, lv_color_t color)
{
    lv_obj_t *label = lv_label_create(parent);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_font(label, dash_font(), LV_PART_MAIN);
    lv_obj_set_style_text_color(label, color, LV_PART_MAIN);
}

void bus542_render(lv_obj_t *parent, const Bus542State &state, bool stale, long now_s)
{
    uint8_t shown = 0;
    for (uint8_t i = 0; i < state.count && shown < BUS542_SHOW; i++) {
        long delta_s = state.arrivals[i].eta_epoch_s - now_s;
        if (delta_s < 0) {
            continue;
        }
        long mins = delta_s / 60;
        char line[40];
        if (state.arrivals[i].live) {
            snprintf(line, sizeof line, "542 - %ld min LIVE", mins);
        } else {
            snprintf(line, sizeof line, "542 - %ld min", mins);
        }
        add_line(parent, line, line_color(stale, state.arrivals[i].live));
        shown++;
    }
    if (shown == 0) {
        add_line(parent, "542 - none", line_color(stale, false));
    }
}
