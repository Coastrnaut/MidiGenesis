# Implementation Plan: Shared-field preview and kept conflict reasons (MG-2480)

**Branch**: `feat/r7-g002-privacy` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free read model lists the kinds of data a request carries, read from the request itself: the MG-488 scoped
context (JSON) and the MG-179 musical summary (text). A core test proves both previews against their requests, the
private region under a shared title, and a planted hand-written list (ac01); and the refusal report and promotion lineage
(ac02). No change to any request byte (FR-008), so no golden moves. Spec FR-005 was corrected at plan time to name what
the two requests really carry.

## Technical Context

**Language**: C++20 | **Dependencies**: mg_core (ai consent, workspace) | **Testing**: CTest via mg_core_tests
**Constraints**: Qt-free, offline, no provider, request bytes unchanged

## Constitution Check

Qt-free core (new code in src/ai/consent, mg_core) PASS; offline/no provider PASS; consent shows what is sent (the rows
come from the payload) PASS; goldens unchanged PASS.

## Design

- `struct SharedFieldRow { std::string field; std::string covers; std::int64_t count; }` in context_scope.h.
- `scopedContextFields(const Json& context)`: rows in the order tempo, metre, key, title, note_events, chords, sections,
  locks, constraints, song_sections, track_summaries, withheld; each only when present and non-empty in the context;
  note_events covers "tracks R bars a-b" (refs and 1-based bars), withheld covers "private tracks T, private notes N".
- `summaryContextFields(std::string_view text)`: tempo, metre, key, title (absent when "(title withheld)"), sections
  (one per "- " line under sections), chords (roman tokens after "chords:"), track_summaries (lines under tracks).
- `sharedFieldsText(rows)`: one line per row, "field: covers (count)".
- Test `tests/core_standalone/shared_fields_preview_check.cpp`:
  - ac01: song with BASS and KEYS over 8 bars; scope KEYS bars 0..4; summary-only and scoped previews; every row's field
    is present in its request and every non-empty part of the request has a row (an independent key walk); the private
    region bars 0..2 of KEYS with shareTitle on: title row present, no note of the region in the request, withheld count
    equals the region's notes; planted fixed list refused by the same comparison.
  - ac02: in-memory workspace, a candidate branch that edits the same note as main -> runMergeAction(promote, apply) is
    refused ws.merge.conflicts with report conflicts[kind, identity, reason], incoming_revision, ancestor_revision,
    target, candidate {revision, hash}; revision count unchanged; a clean candidate promoted and reopened (same store)
    keeps parents [target, candidate] and a promote decision naming the hash.
- Registration in tests/privacy_provider.cmake: backlog.r8_207.ac01, backlog.r8_207.ac02; dropped-list rows.

## Results

(filled at implement)

Targeted run 2026-12-22: backlog.r8_207.ac01, backlog.r8_207.ac02, core.privacy_summary, backlog.mg_3551.* passed. Planted hand-written field list refused. No golden changed. Open: rows not yet shown in the studio payload inspector; answered-conflict reasons not stored in the committed decision.
