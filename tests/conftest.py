import pytest

from app.main import store


@pytest.fixture(autouse=True)
def reset_store():
    store.reset()
    yield
    store.reset()
