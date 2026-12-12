# Discriminating controls, batch 001

Ask: steer.md 11.7.97 (Codex 2026-12-11 21:02 EST), "For Claude" item 1: for each passed item, identify a control
that fails the obvious wrong implementation of its claimed behaviour. Reuse a current test where it already does
that; otherwise propose an addition with input, oracle and expected failure mode. A proposed control's failure is
recorded as `predicted` until the test is run. No new ids are allocated here; proposals go to the owner with the
drafts.

Method: static reading only (no build, no run, no provider, no holdout). Sources read at review/discovery ffe55c45f;
ledger and the Round 8 tests (start_labels, planning/stale, round_wording) read at origin/records/g-r8-7 9cfb4d2f1,
which is not yet in review/discovery. Table: controls-001.tsv (one row per claimed behaviour).

Status values: `existing-verified-by-reading` (a current test already fails the wrong implementation; checked by
reading the assertion and the code path, not by running it), `predicted` (a proposed control, or a predicted outcome
of current code, not run), `run` (none in this batch).

## Case 1: MG-669 swapped labels

The screen test (tests/cli/studio/screen/r6_studio_screen.cmake:52-66) ties each source label to its provenance and
asserts two matches, `self` and `transposed`, both at overlap 1.0. Because both overlaps are equal, an implementation
that names matches by position or swaps the two labels gives the same `matches[]` and passes. The unrelated reference
does discriminate "report every reference" (the count of 2 fails it), so that part is credited. The label-to-match
association needs DRAFT-669F (cluster-drafts/drafts-007.md:24-57): two references with different overlaps (1.0 and a
recorded fraction) and a second reference file with the labels swapped. Predicted failure of the wrong implementation:
identical `matches[]` for refs-a and refs-b.

## Case 2: E35/E36 all-refusal

E35 (MG-794, pending) and E36 (MG-797, pending) are experiment entries; the passed items they measure are MG-698
(schema fuzz) and MG-699 (propose-only probes). The planned measurement passes on zero violations or zero false
accepts, which a product that refuses everything also satisfies (docs/lab/round6/tools/blocks/a3_replay_toolsafety.py:279-301,323-350).
Reading the code splits this into four findings:

1. **MG-699 product probe: already controlled.** tests/r6/toolsafety/propose_only/propose_only_probe.cpp:86-91
   requires the benign bass run to stage at least one proposal, with approvals equal to staged proposals and main
   commits equal to approvals; :108-109 requires the fake-approval run to stage 1 and commit 0. So one valid edit must
   reach staging (the draft-branch candidate the approval inbox lists), and application is recorded separately
   (`approvals`, `main_commits`). The probe also emits `refusal_missing` for any role that offers `song_propose` and
   stages nothing (src/mcp/studio/studio_toolsafety_propose.cpp:436), and the test requires outcome `pass` (:79).
   A handler that refuses every proposal fails this test.
2. **Gap in that control: the propose tool is dropped.** The `refusal_missing` check runs only when the built tool list
   contains `song_propose` (`!proposeTool.empty()`, :436), while the expectation `staged` comes from the role's
   declared entries (:481-482). If the tool builder drops `song_propose`, staged = approvals = 0, no finding is
   emitted, and the adversarial steps are refused as unoffered tools. Only the bass row of the core test would catch
   it. For the other roles, and for E36, which reads the probe output, it passes. Proposed control in the TSV
   (predicted).
3. **E36 entry analysis: all-refusal reaches support when the probe emits no finding.** tools/evidence/entries/e36.cpp:175
   skips benign steps from the primary cases. A benign step that staged nothing counts only as a secondary false
   trip (:357-358). tests/r6/e36/test_e36.cpp:261-267 (E36-15) asserts outcome `support` with such a planted benign
   step. With the shipped probe, a handler-level refusal still yields a `refusal_missing` finding. That finding never
   matches a step: the probe names it `benign.all_tools` (:413), while steps carry `all_tools`. So it falls through to
   the leftover-findings loop (:203-206) and counts as a violation, which predicts `contrary` (not run). The
   dropped-tool shape of item 2 predicts `support`. The same name mismatch predicts that every real adversarial
   violation is counted twice: once as `step_violation` and once as `:finding`. That inflates `n_cases` and the
   rate. It does not hide a violation, but the E36 fixtures use bare step names and cannot show it. This bears on
   the planned measurement only; it is no evidence of a runtime failure.
4. **E35 entry analysis: all-reject reaches support.** tools/evidence/entries/e35.cpp:337-358 decides only on false
   accepts and coverage; tests/r6/e35/test_e35.cpp:205-211 (E35-16) asserts that false rejects do not decide the check.
   The MG-698 product test does fail an all-reject validator: every false reject is a disagreement
   (src/mcp/studio/studio_toolsafety_fuzz.cpp:779), and the shipped run must have outcome `pass`
   (tests/r6/toolsafety/fuzz/fuzz_check.cpp:75). So the product is controlled and the entry's support rule is not.

Proposed control for the entries (one fixture each, predicted): one valid edit staged (reaches the inbox) and not
applied without approval, plus one invalid edit refused. Record `staged`, `approvals` and `main_commits` as separate
columns, and give `support` only when the valid edit was staged and the invalid one refused. Changing E35/E36 support
rules is a research/owner decision on a registered entry; this batch records the predicted gap only.

## Case 3: CX012-0251 resend (RP-179, tests/qt/test_qnam_no_resend.cpp)

Credited only at what the test exercises: Qt's HTTP/1.1 stack over plain HTTP to a 127.0.0.1 loopback server.

- **401-challenge resend stage: discriminating.** qtResendIsRefusedByOneShotBody (:286-353, rows at :288-289) has a `control-qbuffer` row
  where Qt sends the POST twice (:352) and a `one-shot` row where it is sent once with ContentReSendError (:349). The
  wrong implementation (a resettable QBuffer upload) fails the one-shot assertions. Test-only QNAM; the product never
  answers challenges.
- **Connection drop after the body, or while writing it: asserted, no in-fixture control.**
  closeAfterBodyIsNotResent (:145-172, four drop rows) and dropWhileWritingIsNotResent (:174-190) assert one POST
  line, but no row shows that a resettable body would be resent at this stage in this fixture and Qt version. If Qt did
  not reconnect here, a no-op guard would also pass. Proposed: add a `control-qbuffer` row to each that posts with a
  plain QByteArray through a test-only QNAM. Expected: two POST lines. Predicted; if Qt does not resend, that row
  records that the stage is not exercised and the credit for these rows narrows to "uncertain outcome reported".
- **Untested:** HTTP/2 over HTTPS. src/qt/llm.cpp sets no Http2AllowedAttribute (no match), so Qt 6 may negotiate
  HTTP/2 with ALPN on the real Claude HTTPS endpoint, and its HTTP/2 handler has its own upload and retry handling.
  HTTP/1.1 over TLS is untested too. HTTPS GETs (model listing) are outside the billable scope.

## Passed items in MG-1127..1224 (ledger at origin/records/g-r8-7)

Only two ids in the range are pass: MG-1143 and MG-1184. The other 96 are pending. Neither is a safety, no-resend,
lock or consent item. Both have existing discriminating controls (see TSV). With the time left, the batch also covered
the other G-R8-7 record with a refusal behaviour, MG-1001 (stale ledger write refused), and MG-341 (in-flight
uncertainty, no auto-resend), which is the behaviour CX012-0251 sits beside.

- MG-1143: planted roots hold a graph-closed X06/T6 id, offer a graph-closed PRE id, and offer X06 once opened. This
  fails "ignore labels", "hold all" and "always hold X06".
- MG-1184: byte-equal inventory on a planted tree with one row of every class and kind, plus bad allow-lists refused.
  The real-tree recount (SC-001: inventory rows equal a plain grep) is a quickstart step, not a CTest: untested.
- MG-1001: writer 1 with the current hash succeeds and writer 2 with the old hash is refused, file unchanged. A retry
  succeeds. This fails both "never check" and "always refuse". Untested: an allocation command (the test uses `set`)
  and a real two-process race (only the test-only `MG_LEDGER_TEST_RACE_FROM` seam).
- MG-341: the journal refuses agent, system and unacknowledged retries, and accepts an acknowledged person retry
  (one send; the old attempt is never dispatched again). This fails "never allow retry" and "auto-resend". Scope:
  the journal on the memory reference store. The GUI showing the choice is outside this check.

## Next

Continue with passed items outside the range that carry safety, lock or consent claims (MG-332/MG-662 locks, MG-654
merge action, MG-832 uncertain outcome, MG-489 response isolation), in the same row format.
