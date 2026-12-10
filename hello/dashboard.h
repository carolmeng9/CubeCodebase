#pragma once

#include <Arduino.h>
#include <lvgl.h>

#include "bus542.h"

static constexpr uint8_t DASH_MAX_WIDGETS = 4;

enum class WidgetKind : uint8_t {
    Bus542,
};

struct WidgetView {
    WidgetKind kind;
    bool stale;
    Bus542State bus542;
};

struct DashboardSnapshot {
    bool valid;
    long generated_at;
    uint32_t fetched_ms;
    uint8_t count;
    WidgetView widgets[DASH_MAX_WIDGETS];
};

const lv_font_t *dash_font();
void dashboard_init();
bool dashboard_ingest(const char *json);
uint32_t dashboard_copy(DashboardSnapshot &out);
void dashboard_render(lv_obj_t *screen, const DashboardSnapshot &snap);
