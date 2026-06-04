from pathlib import Path

from fastapi import FastAPI, HTTPException
from fastapi.staticfiles import StaticFiles

from .store import UserStore

app = FastAPI(title="Agent Workshop API", version="0.1.0")
store = UserStore()

STATIC_DIR = Path(__file__).resolve().parent.parent / "static"


@app.get("/api/users")
def list_users():
    return store.list()


@app.post("/api/users", status_code=201)
def create_user(payload: dict):
    return store.create(payload)


@app.get("/api/users/{user_id}")
def get_user(user_id: int):
    user = store.get(user_id)
    if user is None:
        raise HTTPException(status_code=404, detail="user not found")
    return user


@app.delete("/api/users/{user_id}", status_code=204)
def delete_user(user_id: int):
    store.delete(user_id)


app.mount("/", StaticFiles(directory=str(STATIC_DIR), html=True), name="static")
