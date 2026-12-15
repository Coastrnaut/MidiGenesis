# Research: Proof E

## R1. Where the run lives before Apply
- Decision: a draft branch `brief/<run>` of the new project. The writer chart is imported there as AI-written notes
  (actor agent "writer"); repairs are candidates there (MG-3590/3596); send events are written there before and after
  each send. Apply commits the kept chart text to main with `importChart(..., Actor::user())`, the MG-3589 Create Apply.
- Rationale: F2's repair loop and open-send rule work on a branch head with a chart source; Round 3 requires prompts
  saved before requests; CLAUDE.md asks autonomous work on a draft branch with explicit person promotion.
- Alternatives: an in-memory scratch store (loses send records on a crash: rejected); writing to main (person-only
  apply broken: rejected).

## R2. The writer request
- Decision: MG-3589's Create request (`buildVerbRequest`, verb create) with a new optional `VerbInput::brief` text that
  adds one `BRIEF` section (the approved brief as canonical JSON plus a plain Band/Feel/Form/Sound summary) before
  FORMAT. The reply is read with `checkVerbReply` (BEGIN CHART ... END CHART, DECLINE, dialect from the profile).
- Rationale: reuses the verb's format guide, limits and reader; empty brief keeps MG-3589 requests byte-identical.
- Alternatives: a separate writer builder (duplicates the format guide and limits: rejected); proof B's historical
  prompts (steer: keep E separate: rejected).

## R3. The interpreter request and reply
- Decision: a deterministic text: the sentence, the profile list (id@version, dialect lanes, kit names, defaults) and the
  `mg.brief/1` schema; the reply must be one JSON object and nothing else. Sent through the same transport as a
  read-only request (verb ask, no write capability); the run record names the step `brief`.
- Rationale: one strict parseable form; Ask has no write path, matching the brief's read-only nature.
- Alternatives: chart-like text format (harder to check field types: rejected); a new Verb enum value (touches every
  verb switch and the call record schema: deferred, the step name is recorded instead).

## R4. Profiles as data
- Decision: two JSON documents compiled into mg_core as text (`brief_profiles.cpp`), each with id, version, dialect,
  lanes (code, role, low/high pitch, articulations), kit (drum names), defaults (tempo, metre, key, sections, groove),
  checks and the offline engine preset (funk -> `funk`, industrial -> `rock`, shown as a stand-in). Hash = SHA-256 of
  the document text; the run records the hashes of profile, interpreter text, writer text and format guide.
- Rationale: "new profiles compose existing capabilities as data"; mg_core reads no files at run time.
- Alternatives: files under resources/ read at run time (adds file access to mg_core: rejected).

## R5. Local reading of a sentence
- Decision: plain token scanning (no regex): genre words via `verbs::dialectNamedIn`, "<n> bpm", "<a>/<b>", key names
  ("E minor", "F# dorian"), "<n> bars", lane words from the profile (bass, horns, guitar...). Said values are explicit;
  everything else comes from the profile defaults, inferred.
- Rationale: deterministic, testable, no send.

## R6. Brief comparison
- Decision: build the kept chart (MG-3571) and compare: tempo (first tempo, +/-0.5 BPM), metre map, key as scale pitch
  classes, section names and bar counts in order, each brief lane has notes, kit drum names used are the profile's;
  tuning "not checked". Offline songs compare the same fields on the composed score (lanes by role).
- Rationale: these are the fields the chart can carry (clarification 2).

## R7. Open sends for brief and write
- Decision (as built, slice 1): the run writes F2's own run events (`chart.repair.sent` / `.outcome` / `.ended`, schema
  `mg.chart.repair.event/1`, with `kind` brief or write and the run id `pe_...`) on the draft branch, so F2's
  `openRepairSends` and `closeOpenSend` cover brief, write and repair sends with no second rule. The brief a run writes
  from is a `proof_e.brief` event (schema `mg.proof_e.run/1`, the brief JSON when under 12 KiB, its hash always).
- Rationale: one rule for all sends of the run.

## R9. How the AI's chart reaches the draft branch
- Decision (as built): an `agent_patch` commit by `Actor::agent("writer")` on the draft branch (the workspace lets an
  agent commit only agent patches, and never on main); the chart's writer metadata is the backend label.
- Rationale: the notes stay AI-written; only the person's Apply (slice 2) writes main.

## R10. Confirming each repair send
- Decision (as built): `RepairOptions::confirm(request)` (MG-3597 addition): asked after the budget is reserved and
  before the sent event; false = declined, nothing sent or recorded as sent, the run ends `declined`.

## R8. Consent and preview
- Decision: the run never sends by itself: each step returns a prepared send (text, bytes, cost) and the window calls
  `confirmAndSend` after the person's confirm. The repair loop gets a transport wrapper that asks the window to confirm
  each repair send (refusal = the loop stops, recorded `declined`).
- Rationale: FR-004/FR-007/FR-009 preview each send; F2's loop already takes a transport function.
