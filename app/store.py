from itertools import count
from threading import Lock


class UserStore:
    def __init__(self):
        self._users: dict[int, dict] = {}
        self._ids = count(1)
        self._lock = Lock()

    def list(self) -> list[dict]:
        return list(self._users.values())

    def get(self, user_id: int) -> dict | None:
        return self._users.get(user_id)

    def create(self, payload: dict) -> dict:
        with self._lock:
            user_id = next(self._ids)
            record = {"id": user_id, **payload}
            self._users[user_id] = record
            return record

    def delete(self, user_id: int) -> None:
        with self._lock:
            self._users.pop(user_id, None)

    def reset(self) -> None:
        with self._lock:
            self._users.clear()
            self._ids = count(1)
