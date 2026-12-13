Ultra-fast native C++20/NEON AST crawler for codebase/directory mapping, symbol lookup, and targeted file/doc
reading.
The cheapest way to understand code: one call replaces a grep plus opening every matching file. Cost ladder,
cheapest first: folder map (~9x smaller than its files) -> 'Class.method' (the body plus all call sites,
~2-7x) -> 'file:L10-50' -> 'file:*' (no saving; only when the whole file is needed, e.g. right before an
edit). Batch every target of a step into one call. Each reply ends with '[crawler] N chars instead of M in
whole files': let it pick the next query shape. A miss names the closest files or symbols, so fix the query
from them instead of guessing paths. An exact symbol name hides names that only contain it; a class over 40
lines comes back as an outline of member signatures with line ranges; a file's import block is shown as
'[HDR L1-N skipped]' (ask 'file:L1-N' when imports matter).
Map a subfolder, not a whole repo. Import lines are not call sites: files that only import a name are listed on
one 'Only imported in' line. A path part matches its exact tail first, then fuzzily. A file as path with no
queries returns the whole file; a bare filename
finds a file whose folder is unknown. Avoid generic names like 'get'. Compact docs too (md, json, yaml, toml,
plist, sh); big logs and data go through a script instead.
Args:
    path: Verified repository/directory root or verified file path on macOS (supports ~; never guess subfolder
        paths—inspect known parent root or query bare filenames first).
    queries: Leave empty first if repo is unmapped to get '=== REPOSITORY AST MAP' (or full file when path is a
        file). For specific targets, batch all into one list ('file:symbol', 'file:L10-50', 'file:*',
        'Class.method', bare filenames when subfolder is unknown, or '~/path/file[:symbol|L10-50|*]').
Returns:
    Compressed '=== REPOSITORY AST MAP' (signatures & line ranges) or exact [DEF]/[REF] code/file scopes.
    A whole-file query that names several files lists their paths instead of dumping them.
