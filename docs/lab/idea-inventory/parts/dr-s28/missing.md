# dr-s28 missing and partly-done ideas (direct read at f91f77541)

Slice: b195 H1 registration draft v8 and the b70 research input (assembled copy plus its five part files). Ideas R-IDEA-42800..42857.

## Making and editing songs
- R-IDEA-42830 (missing): deterministic native repair of hard violations (range, onset outside the window, meter overflow) before any model repair, lock-safe, off by default. No code and no id; MG-682 re-realises with a new seed and MG-1057 only refuses repair inside protected scope.
- R-IDEA-42811 (partly done): study songs must start empty from the brief's fields; the fullsong route still writes windows into the MG-060 reference frame. MG-1133 gives brief input but no planted reference-loaded failure.
- R-IDEA-42801 (partly done): the F16 hard-requirement table and GM drum table are not written yet; only the mock F16 completeness check exists (MG-1147).
- R-IDEA-42839 (partly done): realised-form audit from notes (same-label sections more alike); MG-920 form-score segments from notes but gives no predeclared same-vs-different verdict.
- R-IDEA-42840 (partly done): motif recurrence measured from exported notes alone; recurrence metrics exist on plan data only.

## Recovering from failures and seeing what happened
- R-IDEA-42815 (missing): per-window accepted-at-repair counts and a frozen post-exhaustion rule; repair count one vs two still open (D10).
- R-IDEA-42816 (partly done): study driver outage rule, rate-limit pacing receipt and frozen provider-side classifier; NE6' code covers order and kill/restart only.
- R-IDEA-42817 (partly done): four planted journal faults (disk full, corrupt journal, killed child, counter overflow) each halting with nothing sent.
- R-IDEA-42827 (partly done): role output limit derived from the session budget (backlog row, no id) and a stated limit flag for the fixed AB stage.
- R-IDEA-42831 (partly done): per-window tool-call summary and visible refusal of a fifth staged proposal; only raw receipts exist.
- R-IDEA-42832 (missing): local model identity (quantisation, file hash, LM Studio version) and declared_not_applied settings.
- R-IDEA-42846 (partly done): per-invocation binary hash in result.json and a bundle split route; today only an informational hash in the Python runner.

## Exporting and checking MIDI
- R-IDEA-42843 (partly done): an export loss list with counts (chord map, motifs, planned energy, roles, clamped velocities, resolved overlaps); MG-830 prints rewrite lines only.
- R-IDEA-42824 (missing): oracle-versus-product-validator agreement table, thresholds frozen blind to the tool list.

## Study design and research process
- R-IDEA-42810 (partly done): one check that both arms match on all 19 resource rows; today only matched prompts and fresh workspaces are ledgered.
- R-IDEA-42821 (partly done): the brief grammar and writer-session receipts do not exist yet.
- R-IDEA-42822 (missing): hashed latency/output-token profile extraction scripts that set deadlines and timeouts.
- R-IDEA-42823 (missing): failed-component count sensitivity was proposed in b70 part 4 but is absent from b195's sensitivities.
- R-IDEA-42819 (partly done): a pre-seal minimum-n check; only the run-time guard exists.
- R-IDEA-42849 (partly done): several experiment entries (E11, E39, E47, E51, E04) need redesign before reuse and have no id.
- R-IDEA-42851 (partly done): closeout secret sweep script with an independent scanned count; hash tool ready but not run.
- R-IDEA-42853 (missing): routing of listening findings into backlog entries and planted oracle cases.
- R-IDEA-42854 (missing): research ledger option C with a read-only check; waits on the owner's D-10 choice.
