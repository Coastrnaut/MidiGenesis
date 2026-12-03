"""Run one unittest module's test cases in a few worker processes (build/test speed-up, same CTest name).

Usage: python -I mg_unittest_parallel.py <test_module.py> [--workers N]

The CTest entry keeps its name and its pass/fail meaning: the run passes only if every test case of the module ran
and passed, exactly as `python -I <test_module.py>` would. The cases are split round-robin into at most N groups
(default 4, the project limit on helper processes; MG_TEST_WORKERS overrides); each group runs in its own
`python -I` process, so setUpClass/tearDownClass run once per worker and no state is shared in memory. A worker that
fails to start (Windows 0xC0000142/0xC000012D under load) and printed nothing is retried once. Modules that are run
through this script must not write to fixed shared paths (each case uses its own temporary directory).
"""
from __future__ import annotations

import importlib.util
import os
import subprocess
import sys
import time
import unittest
from pathlib import Path

START_FAILURES = {0xC0000142, 0xC000012D, -1073741502, -1073741523}


def load_module(path: Path):
    spec = importlib.util.spec_from_file_location(path.stem, path)
    module = importlib.util.module_from_spec(spec)
    sys.modules[path.stem] = module
    sys.path.insert(0, str(path.parent))
    spec.loader.exec_module(module)
    return module


def case_ids(module) -> list[str]:
    ids: list[str] = []

    def walk(suite):
        for item in suite:
            if isinstance(item, unittest.TestSuite):
                walk(item)
            else:
                ids.append(item.id().split(".", 1)[1])  # drop the module prefix: Class.test_name

    walk(unittest.defaultTestLoader.loadTestsFromModule(module))
    return ids


def worker(path: Path, ids: list[str]) -> int:
    module = load_module(path)
    suite = unittest.defaultTestLoader.loadTestsFromNames(ids, module)
    result = unittest.TextTestRunner(stream=sys.stderr, verbosity=2).run(suite)
    ran_all = result.testsRun == len(ids)
    return 0 if result.wasSuccessful() and ran_all else 1


def main(argv: list[str]) -> int:
    if len(argv) >= 2 and argv[0] == "--worker":
        return worker(Path(argv[1]).resolve(), argv[2:])
    if not argv:
        print(__doc__)
        return 2
    path = Path(argv[0]).resolve()
    workers = int(os.environ.get("MG_TEST_WORKERS", "4"))
    if "--workers" in argv:
        workers = int(argv[argv.index("--workers") + 1])
    ids = case_ids(load_module(path))
    if not ids:
        print(f"mg_unittest_parallel: no test cases in {path.name}")
        return 1
    workers = max(1, min(workers, len(ids)))
    groups = [ids[i::workers] for i in range(workers)]
    cmd = [sys.executable, "-I", str(Path(__file__).resolve()), "--worker", str(path)]
    start = time.monotonic()

    def spawn(group):
        return subprocess.Popen(cmd + group, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)

    procs = [spawn(g) for g in groups]
    failed = 0
    for n, (group, proc) in enumerate(zip(groups, procs), 1):
        out, _ = proc.communicate()
        code = proc.returncode
        if code in START_FAILURES and not out:
            print(f"[worker {n}] process start failure 0x{code & 0xFFFFFFFF:08X}; retrying once", flush=True)
            proc = spawn(group)
            out, _ = proc.communicate()
            code = proc.returncode
        text = out.decode("utf-8", errors="replace")
        print(f"===== worker {n}/{workers}: {len(group)} cases, exit {code}")
        print(text.rstrip(), flush=True)
        if code != 0:
            failed += 1
    elapsed = time.monotonic() - start
    verdict = "OK" if failed == 0 else f"FAILED ({failed} of {workers} workers)"
    print(f"mg_unittest_parallel: {path.name}: {len(ids)} cases in {workers} workers, {elapsed:.1f} s: {verdict}")
    return 0 if failed == 0 else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
