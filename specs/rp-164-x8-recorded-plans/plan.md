# Implementation Plan: RP-164 (X8) Offline replay of recorded LLM-written MGL plans on the pinned build

**Branch**: `research/paper` (feature dir `specs/rp-164-x8-recorded-plans`) | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/rp-164-x8-recorded-plans/spec.md`

## Summary

Replay the 183 recorded accepted MGL plans of MG-286 (Claude: claude-direct-mgl 54, claude-tools 55; Qwen: local-llm
46, local-llm-tools 28) through the pinned CLI (`midigenesis.exe` sha256 d5590d71…f67b7; `midigenesis_ws.exe`
69333a75…e83371 hash-verified only, not used by any measure). Per plan: validate, compile twice (determinism),
decompile and recompile (roundtrip), compare with the recorded midi_sha256 (census). Generate two parser-only proxy
arms on the same prompts and seeds with the pinned CLI, score stated attributes for all arms, and pair within prompt,
seed and provider. Count MGL construct usage. The analysis plan `docs/lab/paper/exp/x8-plan.md` is committed before
the run; `x8_run.py` produces raw rows, `x8_analyze.py` produces `x8-results.json` and `x8-results.md`.

## Technical Context

**Language/Version**: Python 3 standard library only, run as `python -I`
**Primary Dependencies**: `docs/lab/paper/exp/common.py` (load_project, sha256, canonical_events, summary, PC) and `stats.py` (mcnemar_exact)
**Storage**: raw outputs in gitignored `out/paper-exp/x8/` (worktree); committed summaries in `docs/lab/paper/exp/`
**Testing**: self-checks inside the scripts (hash verification, 183-row count, V2 re-encoder self-check, count reconciliation); `ctest --preset windows-msvc-release -R "^(governance|docs)\."` is not required for a docs/lab-only change but `git diff --check` is run
**Target Platform**: Windows 11 x64, pinned Release binaries in the research worktree
**Project Type**: research experiment (scripts + write-up)
**Performance Goals**: whole run under 15 minutes (183 plans × ~5 CLI calls + 2 proxies × ~85 cells)
**Constraints**: 0 USD, zero outbound connections, no provider, never open `claude-api.txt`, never rebuild, never edit product files, manuscript, argument nodes, ledger.json or docs/lab/round6
**Scale/Scope**: 283 recorded cells (183 plans, 46 failed LLM cells, 54 A4 cells), 30 prompts, 360 recorded A0-A3 cells

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass: no build; pinned MSVC binaries used as is |
| II Local-first, offline, deterministic core | Pass: no network, no provider; measures determinism of the core |
| III Modular engines, safe optional integrations | Pass: no integration touched |
| IV Verified MIDI correctness | Pass: census and roundtrip inspect MIDI bytes and note events |
| V Test-first, evidence-backed | Pass: analysis plan committed before the run; every command logged with full stderr |
| VI Honest, measurable quality | Pass: descriptive design, nulls and not_estimable stated, no quality claim, no Claude-vs-Qwen contrast |
| VII Provenance, privacy, license | Pass: input/script/binary hashes recorded; recorded plans contain no credentials; no copied music |

Post-design re-check: unchanged, all pass.

## Project Structure

### Documentation (this feature)

```text
specs/rp-164-x8-recorded-plans/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md, status.md
├── contracts/x8-results.schema.md
└── checklists/requirements.md, research-quality.md
```

### Source Code (repository root)

```text
docs/lab/paper/exp/
├── x8-plan.md        # analysis plan, committed before the run
├── x8_run.py         # realisations, proxies, logging (raw rows to out/paper-exp/x8/)
├── x8_analyze.py     # scoring, pairing, census, constructs -> x8-results.json / x8-results.md
├── x8-results.json
└── x8-results.md
out/paper-exp/x8/     # gitignored: plans/, proxy/, attempts.jsonl, rows.jsonl, proxy_rows.jsonl, manifest.json
```

**Structure Decision**: same layout as X1-X7 (`exp/` scripts, `out/paper-exp/` raw outputs).

## Inputs and units

Inputs (read only, hashed into the manifest), under `C:/GIT/MidiGenesis/.autonomy/evidence/MG-286/`:
`real-claude-20261201T2103Z/{cells.jsonl,mgl/*.mgl}` (165 cells, 109 plans), `real-qwen-ctx66048-20261202T0220Z/{cells.jsonl,mgl/*.mgl}`
(118 cells, 74 plans), `real-comparative-report-20261202.json` (A0-A3 recorded cells, used only for the not_estimable
statement and coverage), and `docs/protocol/prompts/tuning.json` (30 prompts, sha256 9e7b95a7…).

Units: measures 1-4 and 6 are per plan file (183); measure 5 is per (provider, arm, prompt, seed) cell, paired with the
proxy cell of the same prompt and seed; the summary unit of measure 5 is the prompt at seed 2026 (n = 30 per arm).

## Design decisions (see research.md)

- D1 Realiser: `mgl compile PLAN --seed S --out .mid --project .mgproj` (validator: `mgl validate PLAN`).
- D2 Determinism: second independent process, byte compare MIDI + canonical events.
- D3 Roundtrip: `mgl decompile PROJ --out .mgl`, recompile at S, compare canonical events (X5 procedure) with full
  stderr captured.
- D4 Census: recorded hash is SMF export version 1; CLI writes version 2. A Python SMF re-encoder from the project
  reproduces version 2 (must equal CLI bytes for every realisation) and then emits version 1 for comparison; when no
  same-pitch overlap exists the CLI bytes are compared directly as well.
- D5 Parser proxies: P-text `generate --prompt TEXT --seed S`; P-hint adds `--tempo HINT` and `--preset HINT` if the
  hint is one of the 52 presets. Recorded A0-A3: not_estimable on stated attributes.
- D6 Scoring: tempo first tempo vs hint ±1; key declared project key vs stated key (mode rules in spec
  Clarifications); metre only P021 6/8, P028 7/8. Genre: parser arms only (printed preset vs hint when hint is a
  preset), LLM not_estimable.
- D7 Pairing: within provider, prompt and seed; ITT (a failed recorded cell, a plan the pinned validator rejects or a
  plan that fails to compile = not adherent on every attribute) and PP (realised LLM cells only); a proxy cell that fails
  counts as not adherent in both sets; b/c counts and exact McNemar p (exploratory).
- D8 Constructs: regex keyword counts over plan files per arm.

## Complexity Tracking

None.
