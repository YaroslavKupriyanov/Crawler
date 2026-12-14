<div align="center">
  <img src="assets/icon_crawler.png" width="150" alt="Crawler Icon" />
  <h1>Crawler</h1>
  <p><b>Code Recon for AI Agents</b></p>
  <p>
    <a href="https://gitlab.com/YKupriyanov/Crawler/-/releases/permalink/latest/downloads/crawler-macos-arm64.zip"><img src="https://img.shields.io/badge/Download_macOS-LATEST-111111?style=for-the-badge&logo=apple&logoColor=black&labelColor=9ca3af" alt="Download Crawler for macOS" /></a>
  </p>
  <p>
    <img src="https://img.shields.io/badge/Less_to_Read-9%E2%80%9314x-dc2626?style=flat-square" alt="Less to Read: 9-14x" />
    <img src="https://img.shields.io/badge/Tool_Calls-7x_Fewer-0284c7?style=flat-square" alt="Tool Calls: 7x Fewer" />
    <img src="https://img.shields.io/badge/Lookup_Cost-%E2%88%9287%25-059669?style=flat-square" alt="Lookup Cost: -87%" />
    <img src="https://img.shields.io/badge/Lookup-%3C10_ms-d97706?style=flat-square" alt="Lookup: under 10 ms" />
    <img src="https://img.shields.io/badge/MCP-Read_Only-7c3aed?style=flat-square" alt="MCP: Read Only" />
    <img src="https://img.shields.io/badge/License-GPLv3-2563eb?style=flat-square" alt="License: GPLv3" />
  </p>
</div>

## Why

A code reader for any AI agent, cloud or local. One call answers what usually takes a grep plus opening every
matching file: a folder map of classes and functions with line numbers, one method with every place it is
called, or an exact line range.

**Same answers, 9–14x less to read, 7x fewer calls: $12.51 → $1.60 per 100 lookups on Claude Opus 5.5.**

A real call on this repository, mapping one folder:

```text
$ crawler indexer
=== REPOSITORY AST MAP (5 files; bare names are functions) ===
crawler_indexer.cpp (195L): CrawlerIndexer.collect[L22-57], CrawlerIndexer.invalidate_cache[L59-59], CrawlerIndexer.gather_candidates[L61-85], CrawlerIndexer.is_skipped_dir[L87-99], CrawlerIndexer.is_nested_repo[L101-107], CrawlerIndexer.is_indexable_file[L109-127], CrawlerIndexer.is_ignored_dir[L129-133], CrawlerIndexer.get_mtime_ns[L135-140], CrawlerIndexer.build_entry[L142-181], CrawlerIndexer.find_fresh_entry[L183-195]
crawler_indexer.hpp (57L): class CrawlerIndexer[L13-57]
crawler_requested_files.cpp (61L): CrawlerIndexer.collect_requested[L11-28], CrawlerIndexer.requested_path[L32-47], CrawlerIndexer.has_entry[L49-53], CrawlerIndexer.is_text[L56-61]
crawler_entry_parser.cpp (74L): CrawlerIndexer.parse_lines[L4-37], CrawlerIndexer.is_code_line[L40-58], CrawlerIndexer.qualify_name[L60-74]
crawler_dependency_scorer.cpp (46L): CrawlerIndexer.compute_dependency_scores[L7-46]

[crawler] 952 chars instead of 15934 in whole files: 16.7x less
```

## Install

The prebuilt binary is for macOS 11 or later on Apple Silicon, signed and notarized by Apple. With Homebrew,
no `sudo` needed:

```bash
brew tap YKupriyanov/tap https://gitlab.com/YKupriyanov/homebrew-tap.git
brew trust YKupriyanov/tap
brew install --cask crawler
```

Without Homebrew:

```bash
curl -fL -o /tmp/crawler.zip https://gitlab.com/YKupriyanov/Crawler/-/releases/permalink/latest/downloads/crawler-macos-arm64.zip
unzip -oq /tmp/crawler.zip crawler -d /tmp && sudo mkdir -p /usr/local/bin && sudo mv /tmp/crawler /usr/local/bin/ && rm -f /tmp/crawler.zip
```

Or build it from source, see [Build](#build).

## Connect it to your agent

Any MCP client that runs stdio servers, cloud or local, can use it. It exposes one read-only tool,
`crawl(path, queries)`. Most clients take this config:

```json
{
  "mcpServers": {
    "crawler": { "command": "crawler", "args": ["--mcp"] }
  }
}
```

In Claude Code it is one command:

```bash
claude mcp add crawler -- crawler --mcp
```

Or as a Claude Code plugin, with `crawler` on your PATH:

```text
/plugin marketplace add https://gitlab.com/YKupriyanov/Crawler.git
/plugin install crawler@crawler
```

Also listed in the [official MCP Registry](https://registry.modelcontextprotocol.io/v0/servers?search=io.github.YaroslavKupriyanov/crawler)
(`io.github.YaroslavKupriyanov/crawler`), on [Glama](https://glama.ai/mcp/servers/YaroslavKupriyanov/Crawler) and in the
[Grok Build Directory](https://grok-build.directory/plugins/crawler).

The tool's description is [crawler_guide.md](crawler_guide.md), so the agent learns every query shape and
what it costs from the tool itself. To make it the default way to read code, add one line to your agent's
instructions (`CLAUDE.md`, `AGENTS.md`, `GEMINI.md`):

```text
Use crawl instead of grep or whole-file reads: map a folder first, then read only the symbol or line range you need.
```

No MCP? `crawler <path> [queries...]` works from any terminal or script, and `libcrawler.dylib` (built from
source) exposes the same call through a C API. The server accepts every MCP handshake version from 2024-11-05 to
2025-11-25 and the stateless 2026-07-28 revision.

## What it saves

| Repository | Crawler | grep + read files | Less to read | Fewer calls |
|---|---|---|---|---|
| Crawler (C++, 6 tasks) | 9,280 chars in 6 calls | 86,553 chars in 40 calls | 9.3x | 6.7x |
| NullMessenger (C++, 4 tasks) | 9,660 chars in 4 calls | 132,214 chars in 30 calls | 13.7x | 7.5x |
| Kage (C++, 3 tasks) | 7,003 chars in 3 calls | 77,972 chars in 25 calls | 11.1x | 8.3x |

Measured with [bench/bench.py](bench/bench.py) on three public repositories. The baseline is what an agent
does without the crawler: `grep -rlIF` for each name, then read every file it found in full. A folder map is
compared with reading all the source files in that folder, a line range with reading the whole file.
Medians of 5 runs on an Apple Silicon Mac; tokens are roughly characters / 4 (newer Claude models count about
30% more tokens for the same text, so the real dollar figures below are a few percent higher on both sides).

Per task type on this repository:

| Task | Less to read | Crawler, cold / warm | grep + read |
|---|---|---|---|
| Map a folder | 13.7–16.1x | 4 ms / 0.1 ms | 0 ms, 6–12 calls |
| One method and its callers | 11.0x | 6 ms / 0.3 ms | 5 ms, 5 calls |
| Three methods in one call | 5.7x | 6 ms / 0.5 ms | 17 ms, 10 calls |
| A line range | 4.7x | 6 ms / 0.2 ms | 0 ms, 1 call |

Cold is a fresh process that indexes the folder; warm is a repeated call to the same `crawler --mcp`. The
clock time is small either way. The real cost of the baseline is the extra round trips: every grep and every
file read is another model turn that rereads the whole context.

### In money

Per 100 lookups, using the 13 tasks above. Each call is one model turn that rereads a 50K-token context and
writes about 200 tokens, and the tool's reply is read once as input. List prices of December 2026; a cached
context read costs $0.20 per 1M tokens on Fable 5.2 and Opus 5.5 and $0.075 on Gemini 4 Hydrogen:

| Model (input / output per 1M tokens) | grep + read, cached context | Crawler, cached context | Without prompt cache |
|---|---|---|---|
| Claude Fable 5.2 ($8 / $40) | $17.72 | **$2.20** | $302.72 → **$41.20** |
| Claude Opus 5.5 ($4 / $20) | $12.51 | **$1.60** | $151.36 → **$20.60** |
| Gemini 4 Hydrogen ($1.50 / $7.50) | $4.69 | **$0.60** | $56.76 → **$7.72** |

The bigger the context, the bigger the gap, because every extra call rereads all of it.

### On a subscription

Anthropic does not publish how the 5-hour window is counted. If it follows the API cost above, about 7.8x more
code lookups fit into each window. Writing code costs the same either way, so the whole window grows by less.

| Plan | Code lookups per 5-hour window, grep + read | With Crawler |
|---|---|---|
| Pro | 1x | **≈7.8x** |
| Max | 5x | **≈39x** |

Units are Pro without the crawler. Ultra has no 5-hour window; its weekly budget stretches the same way. A local
model has no window, but every saved call is a saved prompt evaluation: 13 calls instead of 95, and 9–14x less
text to fit into its context.

Reproduce it:

```bash
python3 bench/bench.py --repo /path/to/repo --tasks bench/tasks/crawler.json
```

Models already pack ten targets into one JSON array and read compressed scopes well. What would the rest
of the agent toolbox look like if every tool took a batch?

## Only the essence

Crawler returns only what answers the query: the exact definition, its line range and its call sites, nothing
else. The model reads the actual code instead of recalling it, and even a miss lists the closest real files and
symbols, so there is nothing left to guess. Paths, signatures and line numbers come straight from the files
instead of the model's memory, and with 9–14x less unrelated context, its attention stays on the code that
matters. In our daily work, agents reading through the crawler have not hallucinated an API, a path or a line
number.

## Build

macOS on Apple Silicon (the scanner uses NEON), CMake 3.20+, a C++20 compiler. No other dependencies.

```bash
cmake -B build && cmake --build build -j
ctest --test-dir build
```

This builds `build/crawler` (command line and MCP server), `build/libcrawler.dylib` (C FFI: `crawl_repo`,
`free_result`, `invalidate_cache`) and the test binary.

## Queries

```bash
crawler <path> [queries...]
```

| Query | Returns |
|---|---|
| (no queries) | `=== REPOSITORY AST MAP`: every file with its classes and functions and their line ranges |
| `Class.method` | the definition and its call sites |
| `file:symbol` | one symbol from one file |
| `file:L10-50` | those lines |
| `file:*` | the whole file |
| `file.cpp` | a bare file name: finds the file when its folder is unknown |

Batch every target of a step into one call. Each reply ends with a line like
`[crawler] 952 chars instead of 15934 in whole files: 16.7x less`, which tells the agent whether the next
query should be narrower. A miss names the closest files or symbols. The full guide is
[crawler_guide.md](crawler_guide.md), and it is also the MCP tool's description.

## Languages

Built in: C, C++, Objective-C, Metal, Arduino, Swift, Java, Kotlin, C#, Go, Rust, Python, JavaScript,
TypeScript, PHP, Ruby, Lua, shell, and text formats (Markdown, JSON, YAML, TOML, XML, plist, HTML, CSS, SQL,
INI).

Add a language without rebuilding: put a JSON file in `~/.config/crawler/languages/` (or
`$XDG_CONFIG_HOME/crawler/languages/`).

```json
{
  "name": "dart",
  "extensions": [".dart"],
  "scope": "braces",
  "line_comment": "//",
  "declarations": [["class ", "class"]],
  "method_style": "c_typed",
  "arrow_assigns": true
}
```

`crawler --check-lang <file>` shows which language reads a file, every error in your slots, and the file's map.

## Safety

The crawler only reads. It refuses secret paths before reading them: `.ssh`, `.aws`, `.gnupg`, `.env`,
`.netrc`, `.git-credentials`, `.npmrc`, `.pypirc`, `.docker`, `.kube`, keychains, private keys and key stores
(`.pem`, `.p8`, `.p12`, `.pfx`, `.jks`, `.keystore`, `.kdbx`), including through symlinks. The MCP server
marks the tool `readOnlyHint` and does not reach the network.

## Let's Rock

| Layer | Tool | What It Does |
| :--- | :--- | :--- |
| **1.&nbsp;Phone** | [**BakaBlocker**](https://gitlab.com/YKupriyanov/BakaBlocker) | Stops 260+ built-in 24/7 spyware services and secret phone slowdowns in one tap |
| **2.&nbsp;Desktop** | [**Kage**](https://gitlab.com/YKupriyanov/Kage) | Blocks system telemetry, encrypts DNS, freezes intruders, and enables TLS stealth without changing your IP |
| **3.&nbsp;Network** | Any **VPN** | |
| **4.&nbsp;Messenger** | [**Null Messenger**](https://gitlab.com/YKupriyanov/NullMessenger) | Connects humans, AI agents, and agent swarms over decentralized zero-storage RAM, burns messages in 20 seconds, and teleports rooms every 60 seconds |
| **5.&nbsp;Agents** | [**Crawler**](https://gitlab.com/YKupriyanov/Crawler) | Runs code recon for AI agents: same answers with 9–14x less to read and 7x fewer calls |

## License & Support

**Crawler** is created by **Yaroslav Kupriyanov** and released as **100% Free and Open Source Software** under
[**GNU GPLv3 with Section 7 Attribution & Brand Lock**](LICENSE).

If **Crawler** saves your agents tokens, money and round trips, you can support development via crypto or card:

- **USDT (`TRC20` / Tron):**
  ```text
  TZ39V384pB2zwJQrur9hWtpsLoGkQorpYS
  ```
- **Bitcoin (`BTC`):**
  ```text
  bc1qjuufsawnqkpesg2jgezxq0jdczrmq5hllm2c24
  ```
- **TON / USDT (`TON`) / GRAM:**
  ```text
  UQCjtgngRJ2seJFGaQGfhyx94lBrGn0j5ZJ2oi6-56xd544J
  ```
- **Card / Apple Pay (`Tribute`):** [Support via Card or Apple Pay](https://web.tribute.tg/d/VnP)

---

<div align="center">

### ⭐ If Crawler saved you money, drop a star & share

</div>
