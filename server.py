import os
import time
from datetime import datetime
from fastapi import FastAPI
import httpx
from dotenv import load_dotenv

load_dotenv()
app = FastAPI()

OBA_KEY = os.getenv("OBA_API_KEY", "TEST")
BUS_542_STOP = os.getenv("BUS_542_STOP_ID", "")
LINK_STOP = os.getenv("LINK_STOP_ID", "")
NOTION_KEY = os.getenv("NOTION_API_KEY", "")
NOTION_DS_ID = os.getenv("NOTION_DATA_SOURCE_ID", "")

# Simple in-memory cache so we don't spam upstream APIs
CACHE = {"data": None, "timestamp": 0}
CACHE_TTL_SECONDS = 25


async def fetch_stop_arrivals(client: httpx.AsyncClient, stop_id: str, route_filter: str = None):
    if not stop_id or "XXXXX" in stop_id:
        return {"route": route_filter or "Unknown", "mins": [], "live": False}

    url = f"https://api.pugetsound.onebusaway.org/api/where/arrivals-and-departures-for-stop/{stop_id}.json"
    params = {"key": OBA_KEY, "minutesAfter": 60}
    resp = await client.get(url, params=params, timeout=8.0)
    resp.raise_for_status()
    payload = resp.json()

    now_ms = payload.get("currentTime", int(time.time() * 1000))
    arrivals = payload.get("data", {}).get("entry", {}).get("arrivalsAndDepartures", [])

    mins_list = []
    any_live = False

    for item in arrivals:
        route_name = item.get("routeShortName", "")
        if route_filter and route_filter.lower() not in route_name.lower():
            continue

        is_live = bool(item.get("predicted", False))
        eta_ms = item["predictedArrivalTime"] if is_live else item["scheduledArrivalTime"]
        mins_away = round((eta_ms - now_ms) / 60000)

        if mins_away >= 0:
            mins_list.append(mins_away)
            if is_live:
                any_live = True

    mins_list.sort()
    return {
        "route": route_filter or stop_id,
        "mins": mins_list[:3],  # Next 3 arrivals
        "live": any_live,
    }


async def fetch_notion_todos(client: httpx.AsyncClient):
    if not NOTION_KEY or not NOTION_DS_ID:
        return ["Test Tier 1 proxy", "Print 0.15mm Kongming lock", "Order 50/50 glass"]

    url = f"https://api.notion.com/v1/data_sources/{NOTION_DS_ID}/query"
    headers = {
        "Authorization": f"Bearer {NOTION_KEY}",
        "Notion-Version": "2026-12-01",
        "Content-Type": "application/json",
    }
    # Assumes a checkbox property named "Done"; adjust if your column name differs
    body = {
        "filter": {"property": "Done", "checkbox": {"equals": False}},
        "page_size": 5,
    }

    resp = await client.post(url, headers=headers, json=body, timeout=8.0)
    resp.raise_for_status()
    results = resp.json().get("results", [])

    todos = []
    for page in results:
        props = page.get("properties", {})
        # Find whichever property is the "title" type
        for prop in props.values():
            if prop.get("type") == "title" and prop.get("title"):
                todos.append(prop["title"][0]["plain_text"])
                break
    return todos


@app.get("/dashboard")
async def get_dashboard():
    now = time.time()
    if CACHE["data"] and (now - CACHE["timestamp"] < CACHE_TTL_SECONDS):
        return CACHE["data"]

    async with httpx.AsyncClient() as client:
        bus_542 = await fetch_stop_arrivals(client, BUS_542_STOP, route_filter="542")
        link = await fetch_stop_arrivals(client, LINK_STOP, route_filter="Line")
        todos = await fetch_notion_todos(client)

    result = {
        "updated_at": datetime.now().strftime("%H:%M"),
        "transit": [bus_542, link],
        "todos": todos,
    }

    CACHE["data"] = result
    CACHE["timestamp"] = now
    return result