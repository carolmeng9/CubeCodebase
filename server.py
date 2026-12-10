import asyncio
import time
from contextlib import asynccontextmanager

from fastapi import FastAPI

from widgets import WIDGETS

cache = {}


def refresh_widget(widget):
    try:
        data = widget.fetch()
        cache[widget.TYPE] = {
            "type": widget.TYPE,
            "stale": False,
            "updated_at": time.time(),
            "data": data,
        }
    except Exception as e:
        prev = cache.get(widget.TYPE, {})
        cache[widget.TYPE] = {
            "type": widget.TYPE,
            "stale": True,
            "updated_at": prev.get("updated_at"),
            "data": prev.get("data"),
            "error": str(e),
        }


async def _refresh_loop(widget):
    while True:
        await asyncio.sleep(widget.INTERVAL_SEC)
        await asyncio.to_thread(refresh_widget, widget)


@asynccontextmanager
async def lifespan(app):
    for widget in WIDGETS:
        await asyncio.to_thread(refresh_widget, widget)
    tasks = [asyncio.create_task(_refresh_loop(w)) for w in WIDGETS]
    yield
    for task in tasks:
        task.cancel()


app = FastAPI(lifespan=lifespan)


@app.get("/dashboard")
def dashboard():
    widgets = []
    for widget in WIDGETS:
        entry = cache.get(widget.TYPE)
        if entry is None:
            entry = {
                "type": widget.TYPE,
                "stale": True,
                "updated_at": None,
                "data": None,
                "error": "not yet fetched",
            }
        widgets.append(entry)
    return {"generated_at": time.time(), "widgets": widgets}
