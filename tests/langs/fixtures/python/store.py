import os
from typing import List


class Store:
    """Keeps items; the word def inside this docstring is not a definition."""

    def __init__(self, items: List[str]):
        self.items = items

    @property
    def size(self) -> int:
        return len(self.items)

    async def load(self, path):
        text = "def fake(): pass"
        return open(os.path.join(path, text)).read()


def helper(value):
    def inner():
        return value

    return inner
