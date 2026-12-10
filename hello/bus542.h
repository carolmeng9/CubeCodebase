#pragma once

#include <ArduinoJson.h>
#include <lvgl.h>

static constexpr uint8_t BUS542_MAX_ARRIVALS = 8;
static constexpr uint8_t BUS542_SHOW = 3;

struct Bus542Arrival {
    long eta_epoch_s;
    bool live;
};

struct Bus542State {
    uint8_t count;
    Bus542Arrival arrivals[BUS542_MAX_ARRIVALS];
};

bool bus542_match(const char *type);
void bus542_load(JsonVariant data, Bus542State &out);
void bus542_render(lv_obj_t *parent, const Bus542State &state, bool stale, long now_s);
