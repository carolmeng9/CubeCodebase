#include <Arduino.h>
#include <HTTPClient.h>
#include <WiFi.h>
#include <esp_display_panel.hpp>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <lvgl.h>

#include "dashboard.h"

// Arduino-ESP32 3.0.7, LVGL 8.4.0, ESP32_Display_Panel 1.0.0, ArduinoJson 7.
// Horizontal mirror stays in esp_panel_board_custom_conf.h (ESP_PANEL_BOARD_LCD_MIRROR_X).

using namespace esp_panel::drivers;
using namespace esp_panel::board;

static const char *WIFI_SSID = "(insert SSID here)";
static const char *WIFI_PASS = "(insert password here)";
static const char *MAC_IP = "(insert IP address here)";

static constexpr uint32_t FETCH_PERIOD_MS = 60000;
static constexpr uint32_t MINUTE_PERIOD_MS = 10000;
static constexpr uint16_t HOR_RES = 800;
static constexpr uint16_t LINES = 20;

static LCD *lcd = nullptr;
static lv_disp_draw_buf_t draw_buf;
static lv_disp_drv_t disp_drv;
static lv_color_t *px_buf = nullptr;

static void flush_cb(lv_disp_drv_t *drv, const lv_area_t *area, lv_color_t *px)
{
    lcd->drawBitmap(
        area->x1,
        area->y1,
        area->x2 - area->x1 + 1,
        area->y2 - area->y1 + 1,
        reinterpret_cast<const uint8_t *>(px)
    );
    lv_disp_flush_ready(drv);
}

static void style_screen(lv_obj_t *screen)
{
    lv_obj_set_style_bg_color(screen, lv_color_black(), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_pad_all(screen, 24, LV_PART_MAIN);
    lv_obj_set_style_pad_row(screen, 20, LV_PART_MAIN);
    lv_obj_set_flex_flow(screen, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(screen, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_clear_flag(screen, LV_OBJ_FLAG_SCROLLABLE);
}

static void lvgl_task(void *)
{
    lv_init();
    px_buf = static_cast<lv_color_t *>(heap_caps_malloc(
        HOR_RES * LINES * sizeof(lv_color_t),
        MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT
    ));
    if (px_buf == nullptr) {
        Serial.println("draw buffer alloc failed");
        vTaskDelete(nullptr);
        return;
    }

    lv_disp_draw_buf_init(&draw_buf, px_buf, nullptr, HOR_RES * LINES);
    lv_disp_drv_init(&disp_drv);
    disp_drv.hor_res = lcd->getFrameWidth();
    disp_drv.ver_res = lcd->getFrameHeight();
    disp_drv.flush_cb = flush_cb;
    disp_drv.draw_buf = &draw_buf;
    lv_disp_drv_register(&disp_drv);

    lv_obj_t *screen = lv_scr_act();
    style_screen(screen);

    uint32_t last_tick = millis();
    uint32_t last_draw = millis();
    uint32_t seen = 0;
    bool drew = false;
    for (;;) {
        uint32_t now = millis();
        uint32_t delta = now - last_tick;
        if (delta != 0) {
            lv_tick_inc(delta);
            last_tick = now;
        }

        DashboardSnapshot snap;
        uint32_t gen = dashboard_copy(snap);
        if (!drew || gen != seen || now - last_draw >= MINUTE_PERIOD_MS) {
            dashboard_render(screen, snap);
            seen = gen;
            last_draw = now;
            drew = true;
        }

        lv_timer_handler();
        vTaskDelay(pdMS_TO_TICKS(5));
    }
}

static void wifi_connect()
{
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASS);
    Serial.print("wifi");
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }
    Serial.printf("\nwifi ok %s\n", WiFi.localIP().toString().c_str());
}

static void fetch_dashboard()
{
    char url[64];
    snprintf(url, sizeof url, "http://%s:8000/dashboard", MAC_IP);

    HTTPClient http;
    if (!http.begin(url)) {
        Serial.println("http begin failed");
        return;
    }
    http.setTimeout(8000);
    int code = http.GET();
    Serial.printf("http %d\n", code);
    if (code == 200) {
        String body = http.getString();
        if (!dashboard_ingest(body.c_str())) {
            Serial.println("bad json");
        }
    }
    http.end();
}

static void net_task(void *)
{
    wifi_connect();
    for (;;) {
        if (WiFi.status() != WL_CONNECTED) {
            wifi_connect();
        }
        fetch_dashboard();
        vTaskDelay(pdMS_TO_TICKS(FETCH_PERIOD_MS));
    }
}

void setup()
{
    Serial.begin(115200);

    Board *board = new Board();
    if (board == nullptr || !board->init() || !board->begin()) {
        Serial.println("board begin failed");
        while (true) {
            delay(1000);
        }
    }
    lcd = board->getLCD();
    dashboard_init();

    xTaskCreatePinnedToCore(lvgl_task, "lvgl", 16384, nullptr, 2, nullptr, 1);
    xTaskCreatePinnedToCore(net_task, "net", 16384, nullptr, 1, nullptr, 0);
}

void loop()
{
    vTaskDelay(portMAX_DELAY);
}
