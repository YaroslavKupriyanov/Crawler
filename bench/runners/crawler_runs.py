"""The same tasks through the crawler: one call each, from a fresh process and from a warm MCP server."""

import json
import subprocess
import time


class McpSession:
    """One `crawler --mcp` process; a second call on the same root shows the warm, cached speed."""

    def __init__(self, crawler):
        self._process = subprocess.Popen(
            [crawler, "--mcp"],
            stdin=subprocess.PIPE,
            stdout=subprocess.PIPE,
            text=True,
        )
        self._next_id = 0
        self._send("initialize", {"protocolVersion": "2025-11-25", "capabilities": {}})

    def call(self, root, queries):
        """Returns (reply text, seconds) for one crawl call."""
        started = time.perf_counter()
        result = self._send("tools/call", {"name": "crawl", "arguments": {"path": root, "queries": queries}})

        return result["content"][0]["text"], time.perf_counter() - started

    def close(self):
        self._process.stdin.close()
        self._process.wait()

    def _send(self, method, params):
        self._next_id += 1
        line = json.dumps({"jsonrpc": "2.0", "id": self._next_id, "method": method, "params": params})
        self._process.stdin.write(line + "\n")
        self._process.stdin.flush()

        return json.loads(self._process.stdout.readline())["result"]


def run_cold(
    crawler,
    root,
    queries,
):
    """Returns (reply text, seconds) from a fresh `crawler` process: start, index and answer."""
    started = time.perf_counter()
    reply = subprocess.run([crawler, root, *queries], capture_output=True, text=True, check=True).stdout

    return reply, time.perf_counter() - started
