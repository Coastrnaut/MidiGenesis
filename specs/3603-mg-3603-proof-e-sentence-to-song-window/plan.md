# Implementation Plan: Proof E window (MG-3603)

**Spec**: spec.md. **Design**: research.md, data-model.md and contracts/proof-e.md in
`specs/3602-mg-3602-proof-e-sentence-to-song-core` (read in place).

## Approach

- Core (Qt-free, mg_core): `sentence::applyKept(service, run, actor, brief)` imports the kept chart onto main as the
  person (`importChart` with `Actor::user()`), refuses `candidate.person_only` for a non-person actor and
  `candidate.stale` when main's head is not the one recorded at the preview or the brief hash differs from the run's;
  it records a `proof_e.apply` event on main carrying the brief, its hash, the chart check and the run record.
  `brief::offlineRequest(brief)` maps the brief to a `gen::ComposeRequest` (profile preset, tempo, key, metre,
  sections).
- Window (mg_gui): `BriefEditor` (Band, Feel, Form, Sound as labelled fields with the mark as text, keyboard
  reachable, cost line). `SimpleComposePage` gains Brief and Write; `AiVerbPanel` hosts the proof run: each send's
  preview and confirm, the comparison and chart check beside Apply, Apply and Cancel. Without a transport Write goes
  offline and the page says so.
- Tests: core.proof_e_flow (Apply, stale, Cancel, offline cases); test_proof_e_gui offscreen with a captured transport.

## Constitution check

Qt-free core kept; person-only Apply; no silent fallback (offline announced); no resend; captured replies only.
