# Research: `mg_evidence reproduce` (MG-954)

## R1 One value-class rule for Track C and reproduce
- Decision: reuse MG-907's `tolerance()` and causes-file reader (tools/evidence/equiv_compare.cpp) through a small
  header, moved unchanged.
- Rationale: research rulings D1-D2 already fixed the class by the last object key; MG-907 assigns float_order itself
  within tolerance and limits the causes file to library_unspecified, toolchain_version and input_drift. Two
  classifiers could disagree on the same value.
- Alternatives: a committed per-metric class table (rejected: a second rule that research has not ruled on); float_order
  only from a cause file (rejected: contradicts MG-907's gated behaviour).

## R2 Keeping the report byte-equal while adding tracks
- Decision: the track layer reads the finished report and the two run folders and writes reproduce-track.json; the
  report and stdout are unchanged; with `--track` the exit follows the track verdict.
- Rationale: rule 5.3 allows no new report field; a separate file keeps old-vs-new identity.

## R3 Inputs and the `--bin-root` re-run
- Decision: reproduce re-runs with `--bin-root` as evidence.py does; tests run it only on the MG-823 planted root whose
  synthetic evidence-build record names the development binaries (P class, MG-951 precedent for registered-mode faults
  on a synthetic root). The harness refuses a root equal to the repository checkout.
- Rationale: checklist 5.1 forbids registered-mode runs on registered inputs; the planted root holds no registered
  input. Reported to research in the equivalence log for confirmation (reversible).

## R4 Never over a run of record
- Decision: refuse `--out` inside the results of record, the evidence release or a folder holding a run-all
  summary.json or journal.jsonl (exit 2), besides evidence.py's non-empty refusal.
- Rationale: reproduction-rules.md section 4: the run of record is never overwritten.

## R5 Entry attribution of rendered lines
- Decision: the entry named by the line (`| E-NN |`, `| ENN |`, `r6:num E-NN/`), else the pseudo-entry `rendered`.
- Rationale: per-entry labels need every mismatch attributed; evidence.py's E46 rule already reads the same markers.

## R6 Test registration
- Decision: both new tests inside `if(Python3_EXECUTABLE AND TARGET mg_evidence AND TARGET midigenesis_ws AND TARGET
  midigenesis_studio_core AND TARGET midigenesis)`.
- Rationale: run-all's preflight starts the studio CLI, absent in the Qt-free core build.
