import json
import time
import urllib.request
from datetime import datetime

STOP_ID = "1_71336"
ROUTE_FILTER = "542"
POLL_INTERVAL_SEC = 30
URL = f"https://api.pugetsound.onebusaway.org/api/where/arrivals-and-departures-for-stop/{STOP_ID}.json?key=TEST&minutesAfter=90"


def fetch_542_arrivals():
    with urllib.request.urlopen(URL, timeout=10) as resp:
        payload = json.loads(resp.read().decode("utf-8"))

    now_ms = payload.get("currentTime", int(time.time() * 1000))
    arrivals = payload.get("data", {}).get("entry", {}).get("arrivalsAndDepartures", [])

    results = []
    for item in arrivals:
        if ROUTE_FILTER not in item.get("routeShortName", ""):
            continue

        is_live = bool(item.get("predicted", False))
        eta_ms = item["predictedArrivalTime"] if is_live else item["scheduledArrivalTime"]
        mins_away = round((eta_ms - now_ms) / 60000)

        if mins_away >= 0:
            eta_clock = datetime.fromtimestamp(eta_ms / 1000).strftime("%I:%M %p")
            results.append((mins_away, eta_clock, "LIVE" if is_live else "SCHEDULED"))

    results.sort(key=lambda x: x[0])
    return results


while True:
    now_str = datetime.now().strftime("%I:%M:%S %p")
    print("=" * 50)
    print(f"Route 542 Arrivals | Stop {STOP_ID} (SR 520 & NE 40th St)")
    print(f"Last updated: {now_str} (refreshing every {POLL_INTERVAL_SEC}s)")
    print("-" * 50)

    try:
        buses = fetch_542_arrivals()
        if not buses:
            print("No Route 542 arrivals in the next 90 minutes.")
        else:
            for mins, clock, status in buses:
                label = "DUE" if mins == 0 else f"{mins} min"
                print(f"  Bus 542  |  {label:<8}  |  {clock}  [{status}]")
    except Exception as e:
        print(f"Error fetching data: {e}")

    print()
    time.sleep(POLL_INTERVAL_SEC)