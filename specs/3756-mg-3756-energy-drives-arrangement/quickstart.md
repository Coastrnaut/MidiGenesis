# Quickstart: MG-3756

1. `ctest --preset agent-ninja-release -R "mgl_arrange_group.energy|cli.mgl_contrast|contrast_guard"`.
2. By hand: `midigenesis mgl contrast tests/fixtures/mgl/arrange/energy.mgl` lists one pair without the flag;
   the same plan without `ARRANGE ENERGY` shows `contrast_below_intent`.
