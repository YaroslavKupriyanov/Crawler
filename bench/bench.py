"""Compares the crawler with grep plus whole-file reads on the same tasks.

    python3 bench/bench.py [--repo DIR] [--tasks FILE] [--runs N]

Prints a Markdown table: characters the agent reads (about 4 per token), tool calls, and time. Needs only the
standard library and a built crawler (cmake --build build).
"""

import argparse
import json
import os
import statistics

from runners.baseline import run_baseline
from runners.crawler_runs import McpSession, run_cold

HERE = os.path.dirname(os.path.abspath(__file__))
HEADER = ("| Task | Crawler: chars, calls | grep + read: chars, calls | Less to read | Crawler ms cold / warm "
          "| grep + read ms |\n|---|---|---|---|---|---|")


def main():
    args = _parse_args()
    tasks = _load_tasks(args.tasks)
    session = McpSession(args.crawler)
    rows = [_measure(args, session, task) for task in tasks]
    session.close()
    print(HEADER)

    for row in rows:
        print(_format_row(row))

    crawler_chars = sum(row["crawler_chars"] for row in rows)
    baseline_chars = sum(row["baseline_chars"] for row in rows)
    print(f"\nTotal: {crawler_chars:,} chars in {len(rows)} calls instead of {baseline_chars:,} chars in "
          f"{sum(row['baseline_calls'] for row in rows)} calls ({baseline_chars / crawler_chars:.1f}x less).")


def _parse_args():
    parser = argparse.ArgumentParser(description="Crawler vs grep plus whole-file reads")
    parser.add_argument("--repo", default=os.path.dirname(HERE), help="repository the tasks run on")
    parser.add_argument("--tasks", default=os.path.join(HERE, "tasks", "crawler.json"), help="task list (JSON)")
    parser.add_argument("--crawler", default=os.path.join(os.path.dirname(HERE), "build", "crawler"))
    parser.add_argument("--runs", type=int, default=5, help="runs per task; the median time is shown")

    return parser.parse_args()


def _load_tasks(path):
    with open(path, encoding="utf-8") as handle:
        return json.load(handle)


def _measure(
    args,
    session,
    task,
):
    """Medians over several runs; the warm time is the second call in one MCP server, after its cache is built."""
    root = os.path.join(os.path.abspath(args.repo), task["path"])
    cold = [run_cold(args.crawler, root, task["queries"]) for _ in range(args.runs)]
    session.call(root, task["queries"])
    warm = [session.call(root, task["queries"])[1] for _ in range(args.runs)]
    baseline = [run_baseline(os.path.abspath(args.repo), task) for _ in range(args.runs)]

    return {
        "name": task["name"],
        "crawler_chars": len(cold[0][0]),
        "baseline_chars": baseline[0][0],
        "baseline_calls": baseline[0][1],
        "cold_ms": statistics.median(run[1] for run in cold) * 1000,
        "warm_ms": statistics.median(warm) * 1000,
        "baseline_ms": statistics.median(run[2] for run in baseline) * 1000,
    }


def _format_row(row):
    ratio = row["baseline_chars"] / row["crawler_chars"]

    return (f"| {row['name']} | {row['crawler_chars']:,}, 1 | {row['baseline_chars']:,}, {row['baseline_calls']} "
            f"| {ratio:.1f}x | {row['cold_ms']:.0f} / {row['warm_ms']:.1f} | {row['baseline_ms']:.0f} |")


if __name__ == "__main__":
    main()
