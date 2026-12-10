# Cube dashboard widget server

Minimal FastAPI proxy for the Pepper's Ghost cube. Each feature is one widget file.

also on the esp board plug into uart1 and make sure the switch next to boot is set to uart1

## Run

```bash
python3 -m venv venv
source venv/bin/activate
pip install -r requirements.txt
uvicorn server:app --host 0.0.0.0 --port 8000
```

Bind `0.0.0.0` so the ESP32 can reach this machine on your LAN (not `127.0.0.1`). Then open `http://<this-computer-ip>:8000/dashboard`.

## Debug locally

Fixed Route 542 arrivals, served only on this machine. `BUS542_OFFLINE=1` skips OneBusAway. `--reload` restarts the server when you save a file. Uvicorn is the process that serves the app.

```bash
python3 -m venv venv
source venv/bin/activate
pip install -r requirements.txt
pytest
BUS542_OFFLINE=1 uvicorn server:app --reload --host 127.0.0.1 --port 8000
```

Leave that running, then in a second terminal:

```bash
curl -s http://127.0.0.1:8000/dashboard
```

Open `http://127.0.0.1:8000/dashboard` for the JSON, or `http://127.0.0.1:8000/docs` to call the route from the browser.

`bus542` polls every 60s. The OneBusAway `TEST` key returns HTTP 429 if you poll every 30s.

`bus542` uses stop `1_71335` and keeps only trips whose `tripHeadsign` looks like U-District / University. Stop `1_71336` is the opposite direction (headsign Redmond).

## `/dashboard` JSON

```json
{
  "generated_at": 1765100000.0,
  "widgets": [
    {
      "type": "bus542",
      "stale": false,
      "updated_at": 1765100000.0,
      "data": {
        "stop_id": "1_71335",
        "stop_name": "SR 520 & NE 40th St",
        "arrivals": [
          {"route": "542", "eta_epoch_s": 1765100300.0, "live": true, "headsign": "U-District Station"}
        ]
      }
    }
  ]
}
```

`eta_epoch_s` is an absolute Unix timestamp so the ESP32 can count down locally. If a refresh fails, the last good `data` is kept, `stale` is `true`, `updated_at` stays at the last success, and `error` is added.

## Add a widget

1. Create `widgets/todo.py` with `TYPE` (str), `INTERVAL_SEC` (int), and `fetch() -> dict`.
2. Add it to `WIDGETS` in `widgets/__init__.py` (one line).
3. On the ESP32, add a draw function for that `type`.

## Tests

```bash
pytest
```
