# MG-1083: the 100 census files and why they wait (2026-12-12)

Nothing is retired yet: 0 of 100.

- 2 are ported to C++, with the Python file still in place: `tests/r6/e04/residual_e04.py` and
  `tests/r6/e34/residual_e34.py`. The comparison script `residual-parity.cmake` is written, not run. Remove the two files
  and their rows in `python_census.tsv` and `family_d.tsv` once it has shown equal output.
- 76 are the old-against-new comparison harnesses and their helpers: the `extended-after-audit` rows of
  `tests/governance/repo_structure/family_d.tsv`. Lead ruling of 2026-12-12: they stay, and are not ported, until research
  has read the Linux and Windows reruns and released the held files. They may then simply go, because the rerun uses its
  own clone of the frozen commit 3190b5597.
- 22 wait for the reasons below.

| File | Why it waits |
|---|---|
| `tests/r6/corpus/critique_stored/stored_subset.py` | Imported by the E48 step list scripts/experiments/e48/analysis.py (line 42). Goes with that script (MG-1085). A C++ port exists: stored_builder.cpp. |
| `tests/r6/e15/residual_e15.py` | Tests Python that still runs: poll_process and bound_rows in scripts/experiments/run_experiment.py. Goes with it (MG-1084). |
| `tests/r6/e42/test_e42.py` | Imported by tests/evidence/entries/m4/equiv_m4.py, which stays until research releases the comparison harnesses. |
| `tests/r6/e47/test_e47.py` | Same reader as test_e42.py. |
| `tests/r6/e48/test_e48.py` | Same reader as test_e42.py. |
| `tests/r6/e49/test_e49.py` | Same reader as test_e42.py. |
| `tests/r6/e51/test_e51.py` | Same reader as test_e42.py. |
| `tests/r6/paper/citations/test_citations.py` | Stays: it tests citations.py, which CLAUDE.md allows. The census row could become an exception instead of pending. |
| `tests/r6/paper/claims/residual_family_holm_once.py` | Counts the stats.holm calls inside tests/r6/runner/oracle_evidence.py. It says nothing about the C++ product, so it goes with that file. |
| `tests/r6/runner/tmpclean.py` | Shared clean-up helper. Goes with the last Python test that imports it. |
| `tests/r6/stats/power_reference.py` | Reference values used by test_power.py; stays with it. |
| `tests/r6/stats/stats_reference.py` | Reference values used by test_validation.py; stays with it. |
| `tests/r6/stats/test_construct_stats.py` | Tests stats.py, which stays until the C++ parity check covers every method. |
| `tests/r6/stats/test_effects.py` | As test_construct_stats.py. Also named by a held document (rc1-disclosure-register.md). |
| `tests/r6/stats/test_multiplicity.py` | As test_construct_stats.py. |
| `tests/r6/stats/test_multiverse.py` | As test_construct_stats.py. |
| `tests/r6/stats/test_null_wording.py` | As test_construct_stats.py. |
| `tests/r6/stats/test_power.py` | As test_construct_stats.py. |
| `tests/r6/stats/test_tost.py` | As test_construct_stats.py. |
| `tests/r6/stats/test_validation.py` | As test_construct_stats.py. |
| `tests/scripts/test_workspace_fault_oracle.py` | Needs a new design under a new id (research, specs/1083h-*). |
| `tests/scripts/test_workspace_sqlite_oracle.py` | A C++ oracle exists beside it. Research allows removal after three conditions, all still open in specs/1083h-*: run the Python oracle on both planted copies, a reviewer recomputes the ten migration hashes, and tie the corruption plant to the page size. |

Planned differences of the E34 port: it also refuses `import urllib.request` and `import os, socket`, which the old script
let through. The comparison script prints both cases and does not count them as failures.

Not compared: input that is not valid JSON, where the old E04 script ends with a Python traceback.
