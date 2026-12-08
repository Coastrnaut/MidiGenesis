"""MG-963 (Round 7): the pre-MG-963 run_experiment.py, loaded from the `evidence.r7_oracle_runner` export
(MG_R7_ORACLE_RUNNER, scripts/experiments at tests/r6/runner/slim/old_rev.txt), for the tests that check a result or a
manifest field against names that moved to mg_evidence (validate, Run.raw_tables, Run.check_cluster_counts, the
deviation report and its markers). Load path only: the assertions are unchanged. sys.path is restored after the load,
so later imports still resolve to the repository's scripts/experiments."""
import importlib.util
import os
import sys
from pathlib import Path

NAME = "r7_oracle_run_experiment"


def load():
    if NAME in sys.modules:
        return sys.modules[NAME]
    folder = os.environ.get("MG_R7_ORACLE_RUNNER")
    if not folder:
        raise RuntimeError("MG_R7_ORACLE_RUNNER is not set (CTest fixture evidence.r7_oracle_runner)")
    path = Path(folder) / "scripts" / "experiments" / "run_experiment.py"
    saved = list(sys.path)
    spec = importlib.util.spec_from_file_location(NAME, path)
    mod = importlib.util.module_from_spec(spec)
    sys.modules[NAME] = mod
    try:
        spec.loader.exec_module(mod)
    finally:
        sys.path[:] = saved
    return mod
