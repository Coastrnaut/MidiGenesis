# Tasks: Evidence C08-R3 (RP-068)

**Input**: Design documents from `specs/rp-068-c08-r3-evidence/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/reason-evidence.md, quickstart.md
**Tests**: none requested (research data); validation by quickstart.md checks.
**Order**: third of the four C08 evidence features (after RP-067 T009); all edit `docs/lab/paper/lit/C08.json`
sequentially. Phase B (implement) starts only after the lead's "proceed".

## Phase 1: Setup

- [ ] T001 Snapshot the current `docs/lab/paper/lit/C08.json` to the scratchpad `sk-c08/C08.before-rp068.json` (read-only reference) and confirm the JSON parses
- [ ] T002 Confirm `docs/pdf/repro-napoles-encodingmatters-dlfm2018.pdf` exists and recompute its sha256; compare with `cache_sha256` in `docs/lab/paper/lit/candidates/scout-repro/C08-R3.json`

## Phase 2: Foundational

- [ ] T003 Resolve Nápoles, Vigliensoni and Fujinaga 2018 ("Encoding Matters") identity via Crossref (DOI 10.1145/3273024.3273027: title, authors, DLfM 2018, pp. 69-73) and OpenAlex (bearer header, `select=` fields); append the queries to `docs/lab/paper/lit/search-log-C08.jsonl` (RP-069 reuses this identity result and logs a pointer, not a repeat query)

## Phase 3: User Story 1 - Counted support kept (P1)

**Goal**: three counted links unchanged. **Independent test**: quickstart step 1 shows `C08-R3 3 2`.

- [ ] T004 [US1] In `docs/lab/paper/lit/C08.json` reason C08-R3, confirm the three links (MusPy and Partitura direct; music21 indirect) and the Foscarin et al. contrary entry are unchanged and match `docs/lab/paper/claim-evidence-matrix.csv`; change nothing; leave `revised_text` unchanged

## Phase 4: User Story 2 - Contrary candidate merged (P1)

**Goal**: "Encoding Matters" verified and merged into `contrary` or dropped. **Independent test**: quickstart step 2.

- [ ] T005 [US2] Extract text of `docs/pdf/repro-napoles-encodingmatters-dlfm2018.pdf` to the scratchpad and read the locator (Sec. 3.2-3.3, pp. 71-72, Figs. 3-8); confirm the finding (MusicXML exports of one movement from three programs differ invisibly: unclosed ties, overrun measures, slurs as ties); note any discrepancy
- [ ] T006 [US2] If T002, T003 and T005 pass: append the candidate to C08-R3 `contrary` in `docs/lab/paper/lit/C08.json` with all fields kept, `"revision": 3` (integer), `"merged_from": "scout-repro"`, `directness` "direct", and a `bearing` ("MusicXML can carry notated structure, but whether a file does so faithfully depends on the exporter"); fill empty identity fields only with resolved values; skip if already present under C08-R3
- [ ] T007 [US2] Write one row to `docs/lab/paper/lit/screening-C08.csv` (work_key, title, year, stage full_text, decision include|exclude, reason, claim_reason C08-R3)

## Phase 5: User Story 3 - Argument note (P2)

**Goal**: note follows only from counted or merged works. **Independent test**: quickstart step 3.

- [ ] T008 [US3] Rewrite C08-R3 `argument_note` in `docs/lab/paper/lit/C08.json`: at most 4 sentences; MusPy, Partitura (direct) and music21 (indirect) parse measures, voices, spelling and markings that MIDI lacks; concede "Encoding Matters" (unreviewed): faithful structure depends on the exporter, and Foscarin et al. (many encodings per score) is handled by canonicalising (R4); state the playback clause is a format description attributed to no work

## Phase 6: Polish

- [ ] T009 Run quickstart.md steps 1-4 and the contract checks in `specs/rp-068-c08-r3-evidence/contracts/reason-evidence.md`; confirm reasons C08-R1, R2 and R4 are byte-identical to the T001 snapshot
- [ ] T010 Record the outcome for the Phase B report; status "implemented, awaiting re-review"

## Dependencies

RP-067 T009 → T001-T003 → US1 (T004) → US2 (T005-T007) → US3 (T008) → T009-T010. RP-069 starts after T009.
Parallel: T002 and T003 [different resources], otherwise sequential (single shared file).

## Implementation strategy

MVP = US1 + US2 (verified contrary merge). US3 follows in the same pass over C08-R3.
