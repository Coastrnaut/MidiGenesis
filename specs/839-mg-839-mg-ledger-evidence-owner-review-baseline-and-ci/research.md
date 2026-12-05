# Research: MG-839

- Decision: port the four Python tools into `mg_ledger` subcommands, reusing the MG-837 library.
  Rationale: one portable tool (owner plan step 3). Alternatives: separate executables (more targets, duplicate
  helpers), keep Python (rejected by the owner's C++ tooling amendment).
- Decision: Python reference for page bytes runs the render functions in-process via `python -I -c`.
  Rationale: the scripts only write the real pages, which tests must not touch. Alternative: copy the scripts into a
  scratch repository (needs every linked file for the existence checks: too large).
- Decision: std::regex for the test-script map. Rationale: the Python pattern uses only constructs ECMAScript has with
  the same meaning (`[^\n]*?`, `[^"]+`, `\S`); CMake lines are short. Alternative: hand-written scanner (risk of
  backtracking differences).
- Decision: `re.I` decision regex as lowercase compare plus the three Python extra equivalences (measured with
  Python 3.12: i ~ U+0130/U+0131, k ~ U+212A, s ~ U+017F).
- Decision: CI evidence `recorded_by` = `mg_ledger ci-evidence`. Rationale: honest provenance once the script is gone.
- Decision: baseline negative driver copies the evidence tree once using `baseline evidence-paths` and restores after
  each case. Rationale: string(JSON) over a 3.4 MB ledger re-parses per call (too slow).
