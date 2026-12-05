"""MG-666 (R6-002) preregistered experiment runner: `python -I scripts/r6/run_experiment.py Exx [options]`.

Runs one frozen Round 6 experiment entry of docs/lab/round6/experiments-r6.md: refuses a changed entry hash,
unvalidated methods before confirmatory runs, and registered runs on any build other than the R6-230 evidence build;
calls product behaviour only through the studio CLI; writes manifest.json, attempts.jsonl, deviations.md, result.json
and result.md. See specs/666-mg-666-preregistered-experiment-runner/contracts/runner-cli.md."""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from runner.cli import main  # noqa: E402

if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
