# Quickstart: MG-4837

1. `ctest -R "mg4837_true_guides|mgl_guide_examples_lint|served_guide_examples"`: all green.
2. Save the harmony example of `docs/mgl/grammar.md` and set the piano to `REGISTER C3..G4`. `midigenesis mgl validate plan.mgl --lint` names both cadences and exits with 0.
3. With `REGISTER C3..D5` the warnings are gone.

Texts: [contracts/texts.md](contracts/texts.md). Planted faults: the table in [spec.md](spec.md); patches in `C:/GIT/MidiGenesis-tmp/w-4837/plants/`.
