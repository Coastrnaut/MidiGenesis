# MG-619 plan lint fixtures

What this is: plan lint fixtures: pilot plans, their reconstructions and lab song plans.
How to run it: nothing to run here; the plan lint tests such as `test_mcp_registry` read them (run with `ctest
--preset windows-msvc-release`).

- `p0/final_*.mgl`: the four final pilot P0 plans, copied unchanged from `docs/lab/ep-pilot/` (research lead, 2026-12-02).
- `p0/r0_*.mgl`, `p0/r1_*.mgl`: **reconstructions** of the P0 round-0/round-1 plans (the lab did not commit them), each
  differing from its final plan only in the lines named by the revision log of `docs/lab/ep-pilot/REPORT.md` section 2.
- `songs2/*.mgl`: the eight final lab songs2 plans, copied unchanged from `docs/lab/songs2/`.
- `p1a/*.mgl`: original plans reproducing the deterministic refusal classes of pilot P1a (`docs/lab/p1/RESULTS.md`); the
  refused Qwen text was not kept (F-P1-2), so these are not model output.
- `rules/<rule>_{pos,neg}.mgl`: one plan that triggers each lint rule and one that does not.

All plans are project material (original MGL written for MidiGenesis; no copied songs).
