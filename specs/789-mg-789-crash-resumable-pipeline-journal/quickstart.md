# Quickstart: Crash-resumable pipeline journal

1. Build Release (slot `agent-ninja-release`).
2. `ctest --preset agent-ninja-release -R "^(governance\.r6_journal_atomic|governance\.r6_journal_resume|governance\.r6_journal_torn_record|governance\.r6_journal_kill_points)"` passes.
3. By hand: start `python -I scripts/experiments/evidence.py run-all --dev-bin <bin> --out out/r6-pipeline/x`, stop it
   with Ctrl+C or `taskkill /F /T`, then `python -I scripts/experiments/evidence.py run-all --resume out/r6-pipeline/x
   --dev-bin <bin>`; `out/r6-pipeline/x/resume.json` lists reused and re-run stages.
