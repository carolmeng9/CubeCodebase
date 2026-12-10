# Cube setup notes (Waveshare ESP32-S3-Touch-LCD-7)

## Hardware / wiring
- Board: Waveshare ESP32-S3-Touch-LCD-7 (800x480 RGB LCD, GT911 touch, CH422G IO expander, N16R8).
- Only wiring: one USB-C cable from the Mac to the **UART** port (CH343 chip). UART1/UART2 switch set to **UART1**. Nothing on UART2.
- Mac port: `/dev/cu.usbmodem5C930202571` (UART port). The native USB port does not enumerate reliably (shared with CAN), so don't use it.
- HC-SR04 is scrapped.

## Arduino IDE (Tools menu)
- Board: ESP32S3 Dev Module (or "Waveshare ESP32-S3-Touch-LCD-7" if listed)
- PSRAM: OPI PSRAM
- Flash Size: 16MB
- Partition Scheme: **16M Flash (3MB APP/9.9MB FATFS)** or **Huge APP** (default 1.2MB is too small)
- USB CDC On Boot: **Disabled** (required for the UART port)
- Upload Speed: 115200 if uploads are flaky
- Serial Monitor: 115200 baud
- ESP32 core: Waveshare targets 3.0.7 (3.3.11 was installed; downgrade if display code fails to build)

## Libraries
- ArduinoJson v7
- ESP32_Display_Panel (latest, 1.0.4+; older versions don't support this board)
- ESP32_IO_Expander, esp-lib-utils
- lvgl **8.4.0** (NOT v9)
- Waveshare demo package with matching libraries: https://docs.waveshare.com/ESP32-S3-Touch-LCD-7/Arduino

## lv_conf.h
- Location: `~/Documents/Arduino/libraries/lv_conf.h` (next to the `lvgl` folder, not inside). Copied from `lvgl/lv_conf_template.h`.
- First `#if 0` -> `#if 1`
- `LV_COLOR_DEPTH 16`
- Enable fonts you use, e.g. `LV_FONT_MONTSERRAT_48 1`, and set `LV_FONT_DEFAULT` to an enabled font
- `LV_BUILD_EXAMPLES 0` (saves flash)

## Uploading
- Close anything holding the port (Serial Monitor, Python scripts) before uploading.
- "No serial data received": hold BOOT, unplug/replug USB (or press RST), release BOOT, upload again. Press RST after upload.
- `boot:0x0` in the log = stuck in download mode; press RST.

## Data path (WiFi, working)
- Serial Mac->board writes reset the board (CH343 + macOS reset-line issue), so USB serial was dropped.
- Board polls `http://MAC_IP:8000/dashboard` over WiFi.
- Network: iPhone hotspot with **Maximize Compatibility ON** (2.4 GHz). Keep the hotspot screen open when the board joins. UW WiFi needs a login, so it won't work. Mac and board must both be on the hotspot.
- `MAC_IP` = output of `ipconfig getifaddr en0` on the Mac (on the hotspot, it was 172.20.10.12; it can change). The board was 172.20.10.2.
- Start the server **before** powering the board:
  `uvicorn server:app --host 0.0.0.0 --port 8000`
- Allow Python through the macOS firewall if asked.
- Sanity check: open `http://localhost:8000/dashboard` on the Mac.
- `http -1` on the board = can't reach the server (server not running, wrong IP, or firewall).
- Only dots after "wifi" = can't join the hotspot (hotspot asleep, 5 GHz, or wrong SSID/password; SSIDs can contain curly apostrophes).

## Server
- FastAPI, `server.py` + `widgets/` (each widget: `TYPE`, `INTERVAL_SEC`, `fetch()`).
- `/dashboard` -> `{generated_at, widgets:[{type, stale, updated_at, data}]}`
- bus542: OneBusAway Puget Sound, key=TEST (rate limited, 429s; last-good cache, 60 s interval). Stop **1_71335** toward the U District (headsign "U-District Station"). 1_71336 is Redmond-bound.
- The board computes "now" from `generated_at` + seconds since the fetch (no NTP).

## Display
- Sketch folder name must match the .ino name; all .cpp/.h files go in that folder.
- Pepper's Ghost: mirror the whole display horizontally at the panel level, black background, bright text.
