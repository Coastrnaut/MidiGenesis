# Quickstart: MG-4158

Build (slot, through the build token): `--target mg_core_tests midigenesis_ws midigenesis_studio_core`.

Run: `ctest --preset agent-ninja-release -R "^(backlog\.mg4158\.ac0[1-4]|backlog\.r8_447\.ac0[12]|core\.r6_revision_arms)$"`.

Expected: all pass. Each `backlog.mg4158` test prints its planted case (a fresh seed 1 import standing for the old start)
and fails if the same comparison does not find the fault there.

By hand: `midigenesis_ws import plan.mgl --into p --seed 2`; `studio edit apply --ops edit.json --branch main
--base-revision <head> --project p`; `studio auto revise --project p --plan plan.mgl --constraint c.json --arm
located-repair --json`; `export p --branch auto/revise-1 --format mgproj --out d.mgproj`: the edited note is in d.
