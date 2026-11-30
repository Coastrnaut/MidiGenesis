# Data Model: MG-220 Context compression

## ContextOptions

| Field | Default | Rule |
|---|---|---|
| role | "" | registered role id or "" |
| maxBytes | 8192 | 1024..65536 |
| maxTokens | optional | >= 256; the budget becomes min(maxBytes, 4 x maxTokens) |
| focusFromBar, focusToBar | 0 = none | 1-based, inside the composition, at most 64 bars |

## Context JSON (schema `midigenesis.context` v1)

| Key | Content |
|---|---|
| `revision`, `sequence`, `detail` | content revision, snapshot sequence, and `bars`, `runs` or `sections` |
| `header` | ppq, key, meters, tempos, total_bars |
| `sections` | label, type, start_bar (1-based), bars, energy, tension, locked |
| `tracks` | name, role, channel (1-based), program, engine, locked, notes, low/high |
| `motifs` | name, phrase, identity, length, notes (canonical motif content; optional) |
| `constraints` | id, kind, hard, owner, value (optional; cut to 120 bytes; redacted) |
| `locks` | tracks, notes, chords, sections (verbatim) |
| `features` | entries per bar, run or section, each with chords (optional) and `tracks: {name: {n, lo, hi, v}}` (lo/hi and v optional) |
| `focus` | optional bar entries |
| `retrieval` | revision and note-query hint |
| `omitted` | the classes dropped to fit |

## ContextSummary

Fields: context, text, bytes, budget, estimatedTokens, detail, needs, omitted, error.

## NoteQuery / NoteRetrieval

| Entity | Fields |
|---|---|
| NoteQuery | track, fromBar, toBar, ids, maxNotes (1..1024, default 256) |
| NoteRetrieval | notes (id, track, bar, start, duration, pitch, velocity, locked), missing, revision, truncated, error |

## Errors

| Code | Meaning |
|---|---|
| `orch.ctx.bad_options` | an option is out of range or names an unknown role |
| `orch.ctx.budget_too_small` | the identifiers and needed classes cannot fit the budget |
| `orch.ctx.bad_query` | the note query is invalid (unknown track, bad bar range, bad limit) |
