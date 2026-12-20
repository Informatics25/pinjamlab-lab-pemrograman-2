"""CategoryTree with DFS (stack) and BFS (collections.deque) traversals."""
from __future__ import annotations

from collections import deque


class CategoryNode:
    def __init__(self, name: str) -> None:
        self.name: str = name
        self.children: list[CategoryNode] = []

    def add_child(self, name: str) -> CategoryNode:
        child = CategoryNode(name)
        self.children.append(child)
        return child


class CategoryTree:
    def __init__(self, root_name: str) -> None:
        self._root: CategoryNode = CategoryNode(root_name)

    @property
    def root(self) -> CategoryNode:
        return self._root

    def dfs(self) -> list[str]:
        """Depth-First Search using a list as a LIFO stack."""
        order: list[str] = []
        pending: list[CategoryNode] = [self._root]
        while pending:
            cur = pending.pop()
            order.append(cur.name)
            for child in reversed(cur.children):
                pending.append(child)
        return order

    def bfs(self) -> list[str]:
        """Breadth-First Search using collections.deque as a FIFO queue."""
        order: list[str] = []
        pending: deque[CategoryNode] = deque([self._root])
        while pending:
            cur = pending.popleft()
            order.append(cur.name)
            for child in cur.children:
                pending.append(child)
        return order
