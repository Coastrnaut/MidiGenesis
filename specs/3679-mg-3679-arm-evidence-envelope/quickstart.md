# Quickstart: MG-3679

1. Build Release (`midigenesis`, `mg_core_tests`) through the build token.
2. `ctest --preset agent-ninja-release -R "^(core\.arm_envelope|cli\.envelope|core\.factory_run|core\.experiment_arm)$"`
   through the test token. Expected: all pass.
3. By hand (dev only): plan and run a 4-cell mock factory run (see cli.factory_ask), then
   `midigenesis envelope check RUN/envelope.json` prints `envelope ok gen complete cells 4 delivered 4`.
4. `midigenesis factory plan --arm A --pool P --run R --purpose study` is refused with `study.unpinned`; R stays empty.
5. Edit one value of an envelope: `envelope check` refuses it with `envelope.edited`.
