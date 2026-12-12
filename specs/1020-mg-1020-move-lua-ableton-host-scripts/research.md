# Research: MG-1020

- Decision: docs-absence by running from a folder with no docs and judging outputs (planning note open question 5
  default), not file-open tracing. Rationale: ETW/Process Monitor are heavy and Windows-only. Alternative: delete docs/
  in a full temp copy and rebuild (rejected: a second full build per run; F41/F42 owns the full trace).
- Decision: planted negative `midigenesis validate docs/planted.mid` from the unrelated folder (the file does not
  exist): the run fails and its output names the docs path, so the rule flags it. Rationale: no product test hook
  needed. Alternative: a test-only build flag adding a docs read (rejected: product code change for a test).
- Decision: installed-tree manifest `<WORK>/installed-manifest.txt`, sorted relative paths, `path<TAB>size<TAB>sha256`.
- Decision: PATH for installed runs: Windows `%SystemRoot%\System32;%SystemRoot%`; Linux/macOS `/usr/bin:/bin`.
  Qt DLLs come from the deployed bin folder next to the executable (Windows loader searches the exe folder first).
- Decision: the allow-list entry moves to `tools/daw/ableton/` with the same reason, kept before any broader entry.
- Blob digests (LF, before the move): reaper_import_check.lua
  b712500c012c739a89973c453a503ca010c6c9f5b255bcaeef93fe3b7922264a; MidiGenesisCheck/__init__.py
  2eec7c9325b51b1b0ce98ecd73e9c1e69bb17f5c8442d0f94c790998027bbddb.
