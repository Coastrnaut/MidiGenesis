# Implementation Plan: Stored Round 5 critique subset read through the R6-220 corpus loader

**Branch**: `feat/mg-672-stored-critique-subset` | **Date**: 2026-12-04 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/672-mg-672-stored-round-5-critique-subset-read-through-the/spec.md`

## Summary

Select, through the recorded-plan corpus loader R6-220 (`scripts/r6/corpus/loader.py`, MG-664; it replaces the cut
cassette corpus, so there is no second mining of the evidence), every stored critique text that has the fact list it
was given, and freeze the selection as `tests/r6/critique/stored/manifest.json`. Today that is the MG-642 real-song
stage S5a (Qwen first critique, 3 findings) and S5b (Claude final critique as an MGL diff, 3 changes), each given the
8 S4 guard facts F1..F8: n = 6 items from 2 critique texts. MG-375 result files, MG-286 cells and calls and the
MG-201 session hold no stored critique text (counts, tokens and metrics only) and are listed as not selected with that
reason, as are the 12 other MG-642 stages. No provider call, no copied reply text: items are referenced by path,
pointer and sha256. `governance.r6_critique_stored_corpus` (`python -I`) regenerates the manifest through the loader,
requires byte equality, checks facts, hashes and census rows, and runs planted-failure self-tests.

## Technical Context

**Language/Version**: Python 3 standard library, run with `python -I` (as every governance check).

**Primary Dependencies**: the R6-220 corpus loader (`scripts/r6/corpus/loader.py`: `load()`, `Corpus.records`,
`Corpus.files`, `LOADER_VERSION`, `CENSUS_FILE`, `dumps`, `sha256_lf`, `single_reader_violations`).

**Storage**: one JSON manifest and one README under `tests/r6/critique/stored/`; LF line endings, compared after
CRLF normalisation.

**Testing**: CTest `governance.r6_critique_stored_corpus` (unittest module, prints `critique stored corpus: OK`).

**Target Platform**: Windows x64 developer machine and CI (Python governance step).

**Project Type**: research data freeze (no product code).

**Performance Goals**: the test finishes within its 300 s timeout (loader over 2,865 records takes a few seconds).

**Constraints**: offline, 0 USD, no provider call; no reply text, prompt text, request id or credential copied; only
the loader reads recorded evidence (no new reader under `scripts/r6/`).

**Scale/Scope**: 6 items, 12 not-selected stage rows, 13 not-selected source rows.

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass: no build change; Python governance check like every other `governance.*` test. |
| II Local-first, offline, deterministic | Pass: no network; manifest is byte-deterministic (sorted keys, no time stamp). |
| III Modular, safe integrations | Pass: no provider integration touched. |
| IV MIDI correctness | n/a (no MIDI parsing). |
| V Test-first, evidence | Pass: the named test is written first and shown failing (no manifest) before the builder exists; evidence under `.autonomy/evidence/MG-672/`. |
| VI Honest claims | Pass: recorded data labelled `recorded <model> <date>`; small n stated, never padded; no hand labels. |
| VII Provenance, privacy | Pass: source paths and hashes recorded; no reply text, request id or credential copied. |
| Qt-free core | Pass: no src/ change; mg_core untouched. |

Post-design re-check: unchanged (Pass).

## Project Structure

### Documentation (this feature)

```text
specs/672-mg-672-stored-round-5-critique-subset-read-through-the/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/
│   └── stored-subset.md     # manifest schema and builder CLI contract
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
tests/r6/critique/stored/
├── stored_subset.py                     # builder and checker (imports the R6-220 loader; reads only loader-given paths)
├── test_critique_stored_corpus.py       # governance.r6_critique_stored_corpus
├── manifest.json                        # the frozen subset (deliverable)
└── README.md                            # what the subset is, n, how E48 reads an item (deliverable)
tests/governance/CMakeLists.txt          # test registration only
```

The builder lives under `tests/r6/critique/stored/` (the prompt's file scope), not under `scripts/r6/`, and names no
evidence directory: every evidence path it opens is a `file` value of a loader record.

## Design

1. `stored_subset.build(corpus)`:
   - Find the loader's stage records of kind `stage`. Selected stage keys: `S5a` (kind `critique`, the JSON in field
     `text` holds `findings[]`, each with `facts`, `problem`, `change`) and `S5b` (kind `critic_diff`, `changes[]`,
     each with `evidence`, `statement`, `op`, `new`, `expected`). A selected stage must be graded bindable by the loader.
   - Fact list: the S4 stage record of the same campaign (loader record `stage:MG-642:<campaign>:S4`): its `facts[]`
     in order, ids `F1..Fn` (the MG-642 runner's `factsFromS4`, at most 12 facts, each bounded to 300 characters),
     copied as `{id, text, flagged}`; these are offline measurements, not LLM text.
   - One item per finding/change: `id` (`MG-642:<campaign-short>:S5a:0`), `census_row` {`record_id`, `source`},
     `stage`, `stage_title` (from `preflight.json` via the loader's metadata file list), `kind`, `index`,
     `source_path`, `source_sha256` (from `Corpus.files[source][path]`), `pointer` (`/text#/findings/0` or
     `/changes/0`: JSON pointer into the file, `#` = parse that string as JSON and continue), `item_sha256`
     (sha256 of the canonical JSON of the pointed object), `facts_source_path`, `facts_source_sha256`, `facts`,
     `cited_fact_ids`, `unmatched_fact_ids`, `label` (loader label), `provider`, `model`, `redaction_note`.
   - Other critique-type records in the census: none beyond S5a/S5b today; the builder selects by the stage-key table,
     so a new critique source needs a table entry (Known issues).
   - Not selected: every other MG-642 stage record with a reason from a fixed table (S0 brief, S1/S2 plans, S1.5/S3/S4/
     S6/S8 offline, S7a/S7b judge verdicts whose short decisive_fact cites a pair summary built at request time, not a
     stored fact list; AB album bible; refused/unusable stages with the loader reason), and every census source other
     than the selected one with the reason for its kind (`mg286_run`/`mg286_report`: plan cells and call usage, no
     critique text; `wire_tree`: call usage only, MG-375 result files hold counts and metrics, `critique_stop` only;
     `client_session`: session usage only; `run_meta`: metadata).
   - Header: `schema` `midigenesis.r6.critique_stored.v1`, `feature` MG-672, `r6_id` R6-160, `loader_version`,
     `census_file`, `census_sha256_lf`, `basis`, `n_items`, `n_critique_texts`, `small_n_note`, `labels_note`,
     `redaction_note`, `provider_calls` 0, `usd` 0.
2. CLI: `python -I tests/r6/critique/stored/stored_subset.py write|check` (exit 0 ok, 1 differs or invalid, 2 refused).
3. `validate(manifest, corpus)` returns a list of problems: empty facts, missing/different source or item hash,
   record id not yielded by the loader, source not in the committed census, cited ids, n mismatch, census hash, and
   coverage: every MG-642 stage record and every census source is either selected or in `not_selected` with a
   non-empty reason.
   Traceability of acceptance scenarios to test checks: US1-1 regeneration equality and per-item fields; US1-2 n;
   US1-3 cited ids; US2-1/US2-2 coverage; US3-1..3 planted copies; US3-4 network scan with planted import.
4. Test: committed == regenerated; validate() empty; negative self-tests on deep copies (empty facts, wrong source
   hash, missing hash, unknown record id); network scan of `stored_subset.py` (AST imports: no `socket`, `http`,
   `urllib`, `ssl`, `requests`, `asyncio`, `subprocess`) with a planted copy that imports `urllib.request` failing;
   `loader.single_reader_violations(REPO) == []`; no field named like a request id or reply text in the manifest.

## Evidence

`.autonomy/evidence/MG-672/`: `red.log` (test before the manifest exists), `named-test.log`, `governance-docs.log`,
`count-check.log`, `evidence.json` (command, exit code, log sha256, revision). Home paths replaced by `%USERPROFILE%`.

## Assumptions

- The committed census on main (MG-664) is current; the test fails if it is not (census sha256 in the manifest).
- Fact ids follow S4 order (verified in `tests/tools/real_validation.cpp` `factsFromS4`).
- The S5a text given to S5b as "first critique" is context, not a fact; it is not added to S5b's fact list.
- Item granularity is one finding or change (E48's stored arm counts statements per finding; the splitter is R6-158).

## Known issues

- Selection is by a stage-key table; a future critique source must be added to the table (and to the census) by
  a new MG id, never by editing this frozen manifest in place.
- n = 6 from one campaign and two models: descriptive only (E48 treats it so).
- /speckit-analyze (round 1) LOW findings kept: U1 the stage-key table above; E2 the zero-item edge case has no
  dedicated self-test (the validator does not treat n = 0 as an error; the real data has n = 6).

## Complexity Tracking

None.
