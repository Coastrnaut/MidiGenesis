# Quickstart: MG-4184

From a build with the change:

    ctest --preset agent-ninja-release -R "^(core\.value_ranges_register_|cli\.value_ranges_register|core\.plan_honesty)"

Expected: core.value_ranges_register_{register,nottried,same,planted} and cli.value_ranges_register(_planted) pass; the
planted runs pass only because the checks fail with REGISTER left out or the `not tried` line removed.

By hand: write a plan with `TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER A1..A2 }` and run
`midigenesis mgl validate plan.mgl --value-ranges`: the output names the REGISTER moves with the same notes and ends with
`not tried: ...` (contracts/output.md).
