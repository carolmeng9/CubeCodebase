import time

import server
from widgets import bus542


def test_cache_returns_last_good_when_fetch_raises(monkeypatch):
    good = {
        "stop_id": "1_71335",
        "stop_name": "SR 520 & NE 40th St",
        "arrivals": [{"route": "542", "eta_epoch_s": 1765100000, "live": True, "headsign": "U-District Station"}],
    }
    monkeypatch.setattr(bus542, "fetch", lambda: good)
    server.refresh_widget(bus542)

    first = server.cache[bus542.TYPE]
    assert first["stale"] is False
    assert first["data"] == good
    assert "error" not in first
    updated_at = first["updated_at"]

    def boom():
        raise RuntimeError("429 Client Error")

    monkeypatch.setattr(bus542, "fetch", boom)
    server.refresh_widget(bus542)

    second = server.cache[bus542.TYPE]
    assert second["stale"] is True
    assert second["data"] == good
    assert second["updated_at"] == updated_at
    assert "429" in second["error"]


def test_offline_fetch_skips_network(monkeypatch):
    monkeypatch.setenv("BUS542_OFFLINE", "1")

    def explode(*args, **kwargs):
        raise AssertionError("network")

    monkeypatch.setattr(bus542.urllib.request, "urlopen", explode)
    data = bus542.fetch()

    assert data["stop_id"] == "1_71335"
    assert data["stop_name"] == "SR 520 & NE 40th St"
    assert len(data["arrivals"]) == 2
    assert data["arrivals"][0]["eta_epoch_s"] > time.time()
    assert data["arrivals"][0]["live"] is True
