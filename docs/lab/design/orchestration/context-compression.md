# Context compression (MG-220)

`include/midigenesis/orchestration/context_compression.h` (mg_core, Qt-free).

## Summary

`compressContext(snapshot, options)` returns a deterministic symbolic summary of a composition, as canonical compact
JSON (schema `midigenesis.context` v1). The summary contains:

- the content revision and snapshot sequence;
- a header: PPQ, key, meters, tempos and bar count;
- section anchors: label, type, 1-based start bar, length, energy, tension and lock state;
- track summaries: role, 1-based channel, program, engine, lock state, note count and register;
- the motif library: name, identity, length and the canonical motif notes;
- constraints: id, kind, hard flag, owner and value. A value is cut to 120 bytes and becomes "[redacted]" when it holds
  path-like or secret-like text;
- the lock lists, copied verbatim from the snapshot;
- bar features;
- an optional focus window of up to 64 bars at bar detail;
- a retrieval hint;
- the list of omitted classes.

The composition title is never included.

Each bar feature entry holds the chord symbols, plus per track: the note count `n`, the pitch range `lo`/`hi` and the
mean velocity `v`.

## Budget and detail

The budget is `maxBytes`, from 1024 to 65536 bytes (default 8192). A token budget `maxTokens` (at least 256) is
converted at four bytes per token. This is a labelled estimate, not a tokenizer; actual usage is accounted from what the
provider reports.

The summary tries these levels in order and keeps the first one that fits:

1. one entry per bar;
2. runs of identical bars;
3. one entry per section (chords in order of first appearance, sums, ranges and mean velocity);
4. section level with optional classes the role does not need dropped, one at a time, in this order:
   `constraint_values`, `motif_notes`, `velocities`, `bar_registers`, `chords`.

If nothing fits, the result is `orch.ctx.budget_too_small` with the smallest size reached. Lock and reference ids are
never truncated.

## Role needs

`roleContextNeeds(role)` lists the classes kept for a role. Every role keeps: locks, references, sections, tracks, key,
meters, density, track registers, motif names and identities, constraint ids and energy.

| Class | Also kept for |
|---|---|
| chords | theorist, harmony, harmonic analyst, bass, counterpoint, transition |
| velocities | rhythm, rhythmic analyst, percussion, expression, mix/texture reviewer |
| motif notes | melody, counterpoint, form |
| constraint values | lead composer, form, genre, transition |
| bar registers | orchestrator, mix/texture reviewer |

## Exact-note retrieval

`retrieveNotes(snapshot, query)` returns exact notes for this snapshot revision. A query selects notes either:

- by track and 1-based bar range (by note start); or
- by note ids, in which case unknown ids are listed as missing.

Results are ordered by track order, then start, pitch and id. A query returns at most `maxNotes` notes (1..1024,
default 256); truncation is flagged. An invalid query fails with `orch.ctx.bad_query`.

## Errors

| Code | Cause |
|---|---|
| `orch.ctx.bad_options` | budget out of range, token budget under 256, unknown role, invalid focus window |
| `orch.ctx.budget_too_small` | the identifiers and needed classes do not fit |
| `orch.ctx.bad_query` | unknown track, bad bar range or bad limit |

## Sources

S071 (budgets from actual usage tokens) and S074 (no shipped price constants; estimates are labelled).
