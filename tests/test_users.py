from fastapi.testclient import TestClient

from app.main import app

client = TestClient(app)


def test_list_starts_empty():
    res = client.get("/api/users")
    assert res.status_code == 200
    assert res.json() == []


def test_create_user_returns_id_and_echoes_payload():
    res = client.post(
        "/api/users", json={"name": "Ada", "email": "ada@example.com"}
    )
    assert res.status_code == 201
    body = res.json()
    assert body["id"] == 1
    assert body["name"] == "Ada"
    assert body["email"] == "ada@example.com"


def test_get_unknown_user_is_404():
    res = client.get("/api/users/9999")
    assert res.status_code == 404


def test_created_user_can_be_fetched():
    created = client.post(
        "/api/users", json={"name": "Grace", "email": "grace@example.com"}
    ).json()
    res = client.get(f"/api/users/{created['id']}")
    assert res.status_code == 200
    assert res.json() == created


def test_delete_removes_user():
    created = client.post(
        "/api/users", json={"name": "Linus", "email": "linus@example.com"}
    ).json()
    res = client.delete(f"/api/users/{created['id']}")
    assert res.status_code == 204
    follow_up = client.get(f"/api/users/{created['id']}")
    assert follow_up.status_code == 404
