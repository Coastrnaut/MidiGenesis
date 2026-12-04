# Research: Build provenance (MG-645, R6-003)

## R1 Where the `/fp` mode comes from
- Decision: report the mode mg_core was compiled with from MSVC's predefined macros (`_M_FP_STRICT`, `_M_FP_FAST`,
  `_M_FP_PRECISE`; documented in Microsoft's "Predefined macros" reference), with the configured `/fp:<mode>` flag in the
  generated header as the fallback; MSVC without any /fp option or macro reports `precise`, its documented default
  (measured: the default MSVC 19.51 build defines no `_M_FP_*` macro).
- Rationale: the macro states the actual mode of the translation unit, so a probe tree that adds `/fp:fast` through a
  target option (not `CMAKE_CXX_FLAGS`) is still reported correctly.
- Alternatives: only parsing `CMAKE_CXX_FLAGS` (misses target-level options); querying the compiler at run time (impossible).

## R2 Build type in a multi-config generator
- Decision: per-configuration compile definition `MG_BUILD_TYPE="$<CONFIG>"` on the one helper source.
- Rationale: the Visual Studio generator decides the configuration at build time; `CMAKE_BUILD_TYPE` is empty there.
- Alternatives: `NDEBUG`/`_DEBUG` checks (cannot tell Release from RelWithDebInfo); `file(GENERATE)` per-config headers
  (works, more moving parts).

## R3 Source commit capture
- Decision: at configure time `git rev-parse HEAD` plus `git status --porcelain` (non-empty -> `-dirty`); `unknown` when git
  is missing or the directory is not a checkout. Script mode of the same module makes the three cases testable.
- Rationale: matches the R6-002/R6-230 check (evidence builds configure fresh from a clean detached worktree);
  `CMAKE_SUPPRESS_REGENERATION` means builds never reconfigure on their own, which is acceptable and documented.
- Alternatives: a build-time custom command that re-runs git on every build (always-dirty rebuilds, slower slots).

## R4 Storage of per-revision values
- Decision: three additive `NOT NULL DEFAULT 'unknown'` columns (clarification Q1); engine version reuses schema 9's
  nullable `engine_version` (NULL read as `unknown` by the view helper).
- Rationale: additive migrations keep old projects openable and the safety-copy path unchanged; SQLite applies the
  default to existing rows without rewriting them.
- Alternatives: one JSON column (no per-field CHECK, harder integrity checks); a separate table (extra join per read).

## R5 Manifest digest stability
- Decision: the portable history description writes the new values only when known.
- Rationale: descriptions made before the field existed keep their digest (same rule schema 9 used for `engine`).
