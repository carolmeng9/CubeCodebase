import json
import os
import time
import urllib.request

TYPE = "bus542"
INTERVAL_SEC = 60

STOP_ID = "1_71335"
STOP_NAME = "SR 520 & NE 40th St"
ROUTE_FILTER = "542"
URL = (
    "https://api.pugetsound.onebusaway.org/api/where/"
    f"arrivals-and-departures-for-stop/{STOP_ID}.json"
    "?key=TEST&minutesAfter=90"
)


def toward_udistrict(headsign):
    h = (headsign or "").replace("-", " ").lower()
    return "u district" in h or "university" in h


def _offline_payload():
    now = time.time()
    return {
        "stop_id": STOP_ID,
        "stop_name": STOP_NAME,
        "arrivals": [
            {
                "route": ROUTE_FILTER,
                "eta_epoch_s": now + 4 * 60,
                "live": True,
                "headsign": "U-District Station",
            },
            {
                "route": ROUTE_FILTER,
                "eta_epoch_s": now + 18 * 60,
                "live": False,
                "headsign": "University of Washington",
            },
        ],
    }


def fetch():
    if os.environ.get("BUS542_OFFLINE") == "1":
        return _offline_payload()

    req = urllib.request.Request(URL, headers={"User-Agent": "CubeDashboard/1.0"})
    with urllib.request.urlopen(req, timeout=10) as resp:
        payload = json.loads(resp.read().decode("utf-8"))

    now_ms = payload.get("currentTime", int(time.time() * 1000))
    arrivals = (
        payload.get("data", {}).get("entry", {}).get("arrivalsAndDepartures", [])
    )

    results = []
    for item in arrivals:
        route = item.get("routeShortName", "")
        headsign = item.get("tripHeadsign") or ""
        if ROUTE_FILTER not in route or not toward_udistrict(headsign):
            continue

        live = bool(item.get("predicted", False))
        eta_ms = item["predictedArrivalTime"] if live else item["scheduledArrivalTime"]
        if not eta_ms or eta_ms < now_ms:
            continue

        results.append({
            "route": route,
            "eta_epoch_s": eta_ms / 1000,
            "live": live,
            "headsign": headsign,
        })

    results.sort(key=lambda a: a["eta_epoch_s"])
    return {
        "stop_id": STOP_ID,
        "stop_name": STOP_NAME,
        "arrivals": results,
    }
