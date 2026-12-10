#include "dashboard.h"

#include <ArduinoJson.h>

static SemaphoreHandle_t snapshot_mu = nullptr;
static DashboardSnapshot published = {};
static uint32_t generation = 0;

const lv_font_t *dash_font()
{
    return &lv_font_montserrat_48;
}

struct Module {
    WidgetKind kind;
    bool (*match)(const char *type);
    void (*load)(JsonVariant data, WidgetView &slot);
    void (*render)(lv_obj_t *parent, const WidgetView &slot, long now_s);
};

static void load_bus542(JsonVariant data, WidgetView &slot)
{
    bus542_load(data, slot.bus542);
}

static void render_bus542_slot(lv_obj_t *parent, const WidgetView &slot, long now_s)
{
    bus542_render(parent, slot.bus542, slot.stale, now_s);
}

// One row per widget type. Unknown types never get a row, so ingest skips them.
static const Module MODULES[] = {
    {WidgetKind::Bus542, bus542_match, load_bus542, render_bus542_slot},
};

void dashboard_init()
{
    snapshot_mu = xSemaphoreCreateMutex();
    published = {};
    generation = 0;
}

bool dashboard_ingest(const char *json)
{
    JsonDocument doc;
    if (deserializeJson(doc, json)) {
        return false;
    }

    DashboardSnapshot next = {};
    next.valid = true;
    next.generated_at = doc["generated_at"].as<long>();
    next.fetched_ms = millis();

    for (JsonObject widget : doc["widgets"].as<JsonArray>()) {
        if (next.count >= DASH_MAX_WIDGETS) {
            break;
        }
        const char *type = widget["type"] | "";
        const Module *mod = nullptr;
        for (const Module &candidate : MODULES) {
            if (candidate.match(type)) {
                mod = &candidate;
                break;
            }
        }
        if (mod == nullptr) {
            continue;
        }
        WidgetView &slot = next.widgets[next.count];
        slot.kind = mod->kind;
        slot.stale = widget["stale"] | true;
        mod->load(widget["data"], slot);
        next.count++;
    }

    xSemaphoreTake(snapshot_mu, portMAX_DELAY);
    published = next;
    generation++;
    xSemaphoreGive(snapshot_mu);
    return true;
}

uint32_t dashboard_copy(DashboardSnapshot &out)
{
    xSemaphoreTake(snapshot_mu, portMAX_DELAY);
    out = published;
    uint32_t gen = generation;
    xSemaphoreGive(snapshot_mu);
    return gen;
}

static void add_status(lv_obj_t *screen, const char *text)
{
    lv_obj_t *label = lv_label_create(screen);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_font(label, dash_font(), LV_PART_MAIN);
    lv_obj_set_style_text_color(label, lv_color_hex(0x777777), LV_PART_MAIN);
}

void dashboard_render(lv_obj_t *screen, const DashboardSnapshot &snap)
{
    lv_obj_clean(screen);
    if (!snap.valid) {
        add_status(screen, "waiting");
        return;
    }

    uint32_t elapsed_ms = millis() - snap.fetched_ms;
    long now_s = snap.generated_at + static_cast<long>(elapsed_ms / 1000);

    for (uint8_t i = 0; i < snap.count; i++) {
        const WidgetView &slot = snap.widgets[i];
        for (const Module &mod : MODULES) {
            if (mod.kind == slot.kind) {
                mod.render(screen, slot, now_s);
                break;
            }
        }
    }
}
