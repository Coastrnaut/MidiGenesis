# MG-1127 defaults-identity golden

What this is: the defaults-identity golden of the full-song mock runs.
How to run it: nothing to run here; the test `fullsong.fsa_resume_identity` compares against it (run with `ctest
--preset windows-msvc-release`).

`defaults-identity.json` holds, per variant (`plan_only`, `tool_use`), the sha256 over the requests the scripted mock
adapters received (one flattened string per request, each followed by `\n`) and the final song hash (`report.final.hash`)
of a mock local `real_validation fullsong` run with no MG-1127 option: `--provider local --model fake-local-model
--mock yes --windows first-window-per-track --repairs 1 --critique 0` (default script `ok`).

Captured once with `MG1127_WRITE_GOLDEN=1`, running only the CTest test `fullsong.fsa_resume_identity`, on feat/mg-1127-1133-gen at
693968022 plus the test program only (no change to tests/tools/real_validation.cpp yet), each variant run twice with equal
values. Every later run of `fullsong.fsa_resume_identity` compares against it (FR-008). Never regenerate it after the
feature's code change; a mismatch means the defaults changed.
