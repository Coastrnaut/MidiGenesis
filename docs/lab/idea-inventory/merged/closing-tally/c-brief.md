# C grouping brief (owner decision "C: per capability (Recommended)")

Input: c-input-<G>.tsv: research candidate features (strict-rule behaviours) after removing those inside decided PG groups. Columns: feature_id, label, action, preconditions, artifact, acceptance, n_units, unit_ids, source_keys, merge_note, pg_relation, pg_id.

Group the behaviours into Spec Kit features, one per user-visible capability: the same action family on the same artifact, with shared preconditions. Each behaviour becomes one FR/AC row.

Limits:
- At most 8 AC rows per feature, and about 3 hours of work or less. Split anything bigger.
- Risk classes are kept apart. Privacy, provider, consent and spend asks never share a feature with product or UX asks.
- One actor per feature: musician, operator or researcher.
- Rows with pg_relation=extends become their own feature named "extends PG-NN: ...". Do not merge them into other features. The lead decides whether they fold into the PG feature.
- Do not assign MG ids.

Output c-features-<G>.tsv with one row per AC:
`cap_id(C<G>-001…)  cap_title  actor  risk_class(product|privacy-provider|spend|process)  est_hours  ac_no  behaviour_feature_id  ac_text  pass_fixture  planted_failure  test(name/ctest regex or "to be written")  unit_ids`

Field rules:
- pass_fixture: a concrete input that must pass.
- planted_failure: a concrete wrong implementation that the test must reject.
- Keep both short (25 words or fewer).
- test: name an existing test only if you can see it in the repo (tests/**, read-only); otherwise write "to be written".

Every behaviour feature_id appears exactly once.

Report in 3 lines: the number of behaviours, the number of capability features, the number of splits made for the limits, and the number of named tests.

Rules: no commits. Never open steer.md, docs/lab/owner/**, codex files, reader-receipts/, or any path containing "holdout".

## Codex 11.7.117 grouping challenges (applied 2026-12-11)
- FD-031 (CD-046): split into FD-031a, licence metadata in SMF/MusicXML, and FD-031b, AI and licence marks surviving an external DAW round trip (scripted REAPER). PG-01 covers the AI mark read back by our own reader.
- FE-110 (CE-016): split into FE-110a (archive over 4 GiB), FE-110b (compression) and FE-110c (encryption, with a wrong-passphrase refusal), each at its own size. CE-016 now has 7 ACs.
- FC-039 vs FC-067: they have opposite rules for an unstated tempo or metre, so they are no longer one feature. FC-067 moved to CC-037, marked CONFLICTS. The planner entry point (planner request vs plan prompt) and the artifact must be confirmed before either is specified. This is a decision for the lead or owner, not a merge.
- Resolved (lead, owner decision "as recommnded" = option A): the planner request and the plan prompt are the same entry point, llmPlanRequest at src/orchestration/llm_song_plan.cpp:303-312, which calls planBriefText at plan_editing.cpp:427-449. Today it always sends tempo and metre, unmarked, at :438-439. FC-039/CC-007 stands: unstated tempo and metre are omitted. FC-067/CC-037 is closed as "rejected by the owner: owner chose FC-039" and kept as a record (owner via PM: "Leave them out (Recommended)"). FC-039 also gets the planted failure of today's behaviour, where unstated 120 BPM and 4/4 are sent unmarked. Added AC FC-039+: a stated bit on the brief, and stated values are never overridden or dropped.

## Codex 11.7.122 (applied 2026-12-11)
- FE-100 (part-of PG-02, so not a C feature; fixed in research-features-v2.tsv): the acceptance is reversed. A lock clear plus an edit of the protected material in one commit is refused unless the real acting person may unlock (owner PG-02). Atomic acceptance is now the planted failure.
- FA-043 (merged with FA-082 in v2): the merge holds only because the fixture exercises transposition, rhythmic augmentation, offset and a negative control with explicit tolerances. The anchor is corrected to b85r6/part-4-10.md:51.
- FE-090: the anchor is corrected to part-4-10.md:43 (T12). The AC is now "declared effect on a stated observable, or an explicit invariant".

## PG-extension de-duplication (2026-12-11)
There are 27 extends features over 22 PG ids.
- **PG-47:** CC-002, CE-035 and CE-037 merged into CC-002, actor musician, 3 ACs. They are the same ask: a local edit, rename or bar insertion leaves untouched cells' notes unchanged. The earlier actor tags differed only by agent.
- **Kept apart:**
  - PG-05: CB-001 (researcher study arm) vs CD-047 (musician export check). The actor differs, but both use an independent-reader reparse. The lead may fold CB-001 into CD-047's test harness.
  - PG-30: CE-034 (operator, provider structured output) vs CF-017 (local model, privacy-provider). The risk class differs.
  - PG-40: CA-002 (degenerate-loop flag) vs CA-006 (repetition per role). The acceptances differ.
- **Result:** 25 extends features, 238 capability features in total, plus the CC-037 rejected record.
