"""Run scripts/ledger.py with a fixed clock (MG-838, R6-262): the differential harness compares the ledger bytes that
ledger.py and mg_ledger write, and both write the current second. This wrapper loads ledger.py from its path, replaces
its now() by the value of MG_LEDGER_NOW (mg_ledger reads the same variable) and calls main(); ledger.py itself stays
unchanged. Run with python -I.
usage: fixed_now.py <path to ledger.py> <ledger.py arguments...>"""
import importlib.util
import os
import sys

path = sys.argv[1]
spec = importlib.util.spec_from_file_location("ledger", path)
mod = importlib.util.module_from_spec(spec)
sys.modules["ledger"] = mod
spec.loader.exec_module(mod)
fixed = os.environ.get("MG_LEDGER_NOW") or ""
if fixed:
    mod.now = lambda: fixed
sys.argv = [path] + sys.argv[2:]
sys.exit(mod.main())
