# X8 analysis plan: recorded LLM-written MGL plans replayed on the pinned build (RP-164)

Written and committed before any X8 measurement run. Feature: `specs/rp-164-x8-recorded-plans/`.

## Why

No X1-X7 experiment includes a language model. X8 puts real, recorded model output (the accepted MGL plans of
MG-286) through the pinned build offline, at 0 USD, with no provider and no network.

## Design and limits (stated up front)

- **Descriptive study.** Not confirmatory, not in any preregistered Holm family.
- **One LLM sample per cell.** Each (provider, arm, prompt, seed) has exactly one recorded model answer; nothing here
  estimates model variability.
- **Plans generated on an earlier build.** MG-286 ran 2026-12-01/02 (Claude `claude-opus-5-5`, effort low; Qwen
  `qwen/qwen3.8-27b` Q4_K_M at 66048 context) through `real_validation bench`, which compiles with engine fallback
  off and hashes MIDI export version 1. The pinned build is f30c9b8d (`midigenesis.exe` sha256 d5590d71…f67b7,
  `midigenesis_ws.exe` 69333a75…e83371). The CLI writes MIDI export version 2.
- **Tuning prompts.** The 30 prompts (`docs/protocol/prompts/tuning.json`) were development prompts, not held out.
- **Selection.** Only accepted plans have files; plans exist for 54 claude-direct-mgl, 55 claude-tools, 46 local-llm
  and 28 local-llm-tools cells (183). Failed cells (2 Claude, 44 Qwen) have no plan.
- **Disclosed pre-plan look.** Before writing this plan I (a) compiled one plan (claude-direct-mgl P001 seed 2026)
  once to learn the hash convention (its CLI MIDI sha256 equalled the recorded hash), and (b) listed the top-level
  keyword frequencies over all plan files. No other outcome was looked at. The probe output is in
  `out/paper-exp/x8/probe/` and is not used.

## Inputs (hashed into the manifest)

`.autonomy/evidence/MG-286/real-claude-20261201T2103Z/{cells.jsonl,mgl/}`,
`.autonomy/evidence/MG-286/real-qwen-ctx66048-20261202T0220Z/{cells.jsonl,mgl/}`,
`.autonomy/evidence/MG-286/real-comparative-report-20261202.json`, `docs/protocol/prompts/tuning.json`. Every plan
file's sha256 must equal its cell's `mgl_sha256`.

## Measures

1. **Acceptance:** `mgl validate PLAN` exit 0, and `mgl compile PLAN --seed S` exit 0, per plan (S = cell seed).
   Counts per arm.
2. **Determinism (X1 style):** a second `mgl compile` in a separate process; byte-identical MIDI and identical
   canonical note events. Counts per arm.
3. **Roundtrip (X5 style):** `mgl decompile PROJ --out RT.mgl`, `mgl compile RT.mgl --seed S --project RT.mgproj`;
   identical canonical events (count), preserved fraction (median, minimum), and the number of
   `mgl.decompile.overlap` warnings, read from full stderr (not tails).
4. **Census:** recorded `midi_sha256` (export version 1) vs the pinned realisation. Rule: if the realisation has no
   same-pitch overlap within any track (in the version-2 note order), version 1 and 2 bytes are equal and the CLI bytes
   are compared directly. Otherwise a Python re-encoder of the project is used, trusted only if in version-2 mode it
   reproduces the CLI MIDI bytes for every realisation; else those rows are `not_comparable`. Categories: identical,
   drift (comparable and different), not_comparable. Drift rows are listed, not hidden.
5. **Plan + engines vs parser-only, on stated attributes.**
   - Recorded A0-A3: stated-attribute adherence is **not_estimable** (only O1-O5 and a hash are recorded; no pinned
     binary exposes those arms). A4 likewise (refinement not exposed by the CLI).
   - Pinned-build parser-only proxies on the same prompt and seed: **P-text** `generate --prompt TEXT --seed S`;
     **P-hint** the same plus `--tempo HINT` and `--preset HINT` when the hint genre is one of the 52 presets.
   - Attributes (X2 scorer, declared key): tempo = first tempo within ±1 BPM of the prompt's hint; key = project key
     tonic equals the stated tonic and, if a mode is stated, scale matches (minor ≡ minor|aeolian, major ≡
     major|ionian, other modes exact); metre only where a fraction is written (P021 6/8, P028 7/8). Key text regex:
     `\bin ([A-G])(-sharp|-flat)?(?: (major|minor|mixolydian|dorian|lydian|phrygian|locrian))?\b` (first match whose
     letter is a note name). Genre: scored for proxies only (resolved preset equals the hint when the hint is a
     preset); LLM genre **not_estimable** (MGL has no genre field).
   - Pairing: within provider, prompt and seed (LLM arm vs proxy). No Claude-vs-Qwen contrast.
   - Sets: **ITT** (failed recorded cell, pinned rejection or compile failure = not adherent on every attribute; proxy
     failure = not adherent) and **PP** (realised LLM cells only).
   - Seeds: 2026 primary (30 prompts per arm); 7 sensitivity (prompts with a seed-7 cell). Extra Qwen seed 7/99 cells
     of the first pass enter measures 1-4 and 6 only (none duplicates a seed-7 pair).
   - Statistics: per attribute n, both, LLM-only (b), proxy-only (c), neither; exact two-sided McNemar p on b, c
     (exploratory, no correction, no intervals).
6. **Construct usage:** per provider and arm, number and share of plan files using each construct: PPQ, TEMPO>1
   (tempo change), METER other than 4/4, SECTION count, ENERGY ramp (`TO`), HARMONY, THEME, `FROM` (derived theme),
   TRANSFORM, MOTIF, RHYTHM, PHRASE, PATCH, explicit ENGINE, per-section IN override, MUTE, DENSITY, REGISTER,
   INSTRUMENT, ROLE.

## Reporting

Deterministic measures 1-4 are counts, no Bernoulli intervals. Nulls and not_estimable are stated plainly. No claim
of musical quality. The CLI compile path uses its default engine fallback; fallback notes are counted. Outputs:
`exp/x8-results.json` and `exp/x8-results.md` (generated from the JSON), raw data in `out/paper-exp/x8/`.
