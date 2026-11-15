import asyncio
import base64
import json
import os
from io import BytesIO
from typing import Any, Dict, Set

import uvicorn
from fastapi import Body, FastAPI, Request, WebSocket, WebSocketDisconnect
from fastapi.responses import HTMLResponse
from fastapi.staticfiles import StaticFiles
from fastapi.templating import Jinja2Templates
from PIL import Image

from web import kiosk
from web.engine import (
    ENGINE_CONSTANTS,
    ENGINE_FUNCTIONS,
    ROBOEYES_ANGRY,
    ROBOEYES_CENTER,
    ROBOEYES_DEFAULT,
    ROBOEYES_HAPPY,
    ROBOEYES_TIRED,
    RoboEyes,
)


PORT = int(os.getenv("PORT", "8000"))
APP_DIR = os.path.dirname(os.path.abspath(__file__))
TEMPLATES_DIR = os.path.join(APP_DIR, "templates")
STATIC_DIR = os.path.join(APP_DIR, "static")

app = FastAPI(title="RobotEyes WEB")
app.mount("/static", StaticFiles(directory=STATIC_DIR), name="static")
templates = Jinja2Templates(directory=TEMPLATES_DIR)

engine = RoboEyes(width=1024, height=700, fps=50)
clients: Set[WebSocket] = set()
clients_lock = asyncio.Lock()
state_lock = asyncio.Lock()


async def broadcast_state() -> None:
    payload = json.dumps(engine.snapshot())
    dead = []
    async with clients_lock:
        for ws in list(clients):
            try:
                await ws.send_text(payload)
            except Exception:
                dead.append(ws)
        for ws in dead:
            clients.discard(ws)


async def engine_loop() -> None:
    dt_ms = 30
    while True:
        async with state_lock:
            engine.update(dt_ms)
            await broadcast_state()
        await asyncio.sleep(dt_ms / 1000)


async def call_engine(name: str, args: list[Any] | None = None, kwargs: Dict[str, Any] | None = None) -> Any:
    args = args or []
    kwargs = kwargs or {}
    async with state_lock:
        result = engine.apply(name, *args, **kwargs)
        await broadcast_state()
        return result


@app.on_event("startup")
async def startup() -> None:
    app.state.engine_task = asyncio.create_task(engine_loop())


@app.on_event("shutdown")
async def shutdown() -> None:
    task = getattr(app.state, "engine_task", None)
    if task:
        task.cancel()


@app.get("/", response_class=HTMLResponse)
async def eyes(request: Request):
    return templates.TemplateResponse(request=request, name="eyes.html")


@app.get("/config", response_class=HTMLResponse)
async def config(request: Request):
    return templates.TemplateResponse(request=request, name="config.html")


@app.get("/api/state")
async def api_state():
    return engine.snapshot()


@app.get("/api/functions")
async def api_functions():
    return {
        "constants": ENGINE_CONSTANTS,
        "functions": ENGINE_FUNCTIONS,
        "state": engine.snapshot(),
    }


@app.post("/api/call")
async def api_call(payload: Dict[str, Any] = Body(...)):
    name = payload.get("name")
    args = payload.get("args", [])
    kwargs = payload.get("kwargs", {})
    if not isinstance(name, str) or not name:
        return {"ok": False, "error": "Missing function name"}
    if not isinstance(args, list):
        return {"ok": False, "error": "args must be a list"}
    if not isinstance(kwargs, dict):
        return {"ok": False, "error": "kwargs must be an object"}
    try:
        result = await call_engine(name, args=args, kwargs=kwargs)
    except Exception as exc:
        return {"ok": False, "error": str(exc)}
    return {"ok": True, "result": result, "state": engine.snapshot()}


@app.post("/api/background")
async def api_background(payload: Dict[str, Any] = Body(...)):
    data_url = payload.get("dataUrl")
    if not isinstance(data_url, str) or not data_url.startswith("data:") or "," not in data_url:
        return {"ok": False, "error": "Missing dataUrl"}

    try:
        _, encoded = data_url.split(",", 1)
        raw = base64.b64decode(encoded)
        image = Image.open(BytesIO(raw))
        image = image.convert("RGBA")
        target_path = os.path.join(STATIC_DIR, "eva-background.png")
        image.save(target_path, format="PNG")
        return {"ok": True, "path": "/static/eva-background.png", "size": image.size}
    except Exception as exc:
        return {"ok": False, "error": str(exc)}


# ---- Kiosk display (what the Pi screen shows) ----------------------------------

def _kiosk_error(exc: Exception) -> Dict[str, Any]:
    return {"ok": False, "error": str(exc), **kiosk.status()}


@app.get("/api/kiosk")
async def api_kiosk_status():
    return {"ok": True, **await asyncio.to_thread(kiosk.status)}


@app.post("/api/kiosk/show")
async def api_kiosk_show(payload: Dict[str, Any] = Body(...)):
    """Show a target on the screen now: roboteyes | homeassistant | off."""
    try:
        return {"ok": True, **await asyncio.to_thread(kiosk.show, str(payload.get("target", "")), PORT)}
    except Exception as exc:
        return _kiosk_error(exc)


@app.post("/api/kiosk/startup")
async def api_kiosk_startup():
    """Show whatever is saved as the startup choice (called at desktop login)."""
    try:
        return {"ok": True, **await asyncio.to_thread(kiosk.show_startup, PORT)}
    except Exception as exc:
        return _kiosk_error(exc)


@app.post("/api/kiosk/settings")
async def api_kiosk_settings(payload: Dict[str, Any] = Body(...)):
    """Save the startup choice and/or the URLs."""
    try:
        await asyncio.to_thread(kiosk.save_settings, payload)
        return {"ok": True, **await asyncio.to_thread(kiosk.status)}
    except Exception as exc:
        return _kiosk_error(exc)


@app.websocket("/ws")
async def ws_endpoint(websocket: WebSocket):
    await websocket.accept()
    async with clients_lock:
        clients.add(websocket)
    try:
        await websocket.send_text(json.dumps(engine.snapshot()))
        while True:
            await websocket.receive_text()
    except WebSocketDisconnect:
        pass
    finally:
        async with clients_lock:
            clients.discard(websocket)


if __name__ == "__main__":
    uvicorn.run("app:app", host="0.0.0.0", port=PORT, reload=False)
