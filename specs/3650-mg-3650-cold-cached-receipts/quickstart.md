# Quickstart: MG-3650

1. Build Release (agent-ninja-release, through the build token).
2. Run `ctest --preset agent-ninja-release -R "experiment_(receipts|runner_fixes|coverage|arm|scaffold)|review_queue_unit|morph"`.
3. receipts_test.py prints one line per case:
   - the speed success case;
   - each refusal code;
   - the experiment cold run then warm rerun (receipt 1 unchanged, report copies 1 and 2);
   - Morph cold then warm with a history folder.

## Recorded results

(filled in after implementation)
