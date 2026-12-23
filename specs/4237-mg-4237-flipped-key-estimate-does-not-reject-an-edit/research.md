# Research: MG-4237

## R1. What decides the key field today

- Decision: keep `keyVerdictNotesOnly` (src/analysis/adherence/adherence_instrument.cpp) as the only source of the
  estimate, before and after; the new rule reads its `status`, `realisedText` and `margin` and does not change them.
- Rationale: FR-010 freezes the estimate and the instrument. `scoreVsTargets` sets the key field's `pass` to
  `status == "met"`, so "the estimate left the asked key" is exactly "pass true before, false after".
- Alternatives: weaken the estimate (refused: frozen); trust the declared key alone (refused: MG-2641 planted exactly that
  rule and must keep failing, tests/orchestration/recheck/delivered_notes_recheck_check.cpp).

## R2. Scale share

- Decision: note time (duration in ticks) of notes on tracks whose role is not drums or percussion, with pitch class in the
  asked scale's pitch-class set (`theory::findScale` + `theory::scalePitchClasses`, as the instrument's `scaleSet`), over all
  such note time; rounded to 6 decimals; no bass weighting.
- Rationale: research reports "the share of note time in the stated scale" (rp452 rule 10); a plain share is easy to read
  and to check by hand.
- Alternatives: the estimate's weighted histogram (bass x2) — it would tie the rule to the estimate's internals.

## R3. Declared key

- Decision: "unchanged" = `keyDeclared` true before and after, and `key` equal (tonic and scale name). "Asked" = the
  declared key after has the asked tonic and the same scale pitch-class set as the asked key.
- Rationale: a song without a declared key carries the default C major, which says nothing (AC-4: judged as today).

## R4. Research paths

- Findings: `recheckBriefConstraints` is called by the critique iteration (`iterateCritique`; `studio lab critique-loop`
  sets no brief, so E56's A4 re-derivation has no re-check), by the autonomous loop (`studio auto run`, used by E29;
  `studio auto album`, used by E31/E32) and by the revision arms (`studio auto revise`, file owned by another agent).
- Decision (research's answer, agreed by the lead on 2026-12-22, replacing the first draft's `scale_share_v2` default):
  the default is `estimate_v1` everywhere; `studio auto run`, `auto album` and `auto revise` take `--key-recheck`; the
  studio window and new factory or song plans name `scale_share_v2`. So E29 (hash-pinned in
  tests/fixtures/r7/auto_trace/oracle.json, not edited), E31 and E32 give the same results on old and new builds,
  unedited. Recorded results are files and stay unchanged. When the old rule refuses an edit only for the flip, the
  person is told the option on standard error only: research checked that E29, E31 and E32 store and hash the exact JSON
  answer, and standard error is not stored.

## R5. Record shape

- Decision: optional keys only (`key_check`, `warnings` in the re-check JSON; `warning`, `key_check` in a loop step), added
  only when the estimate left the asked key under `scale_share_v2`.
- Rationale: FR-009 byte-identity for every other record, including the E29 oracle traces.
