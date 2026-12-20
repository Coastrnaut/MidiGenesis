# Quickstart: MG-1401

1. Build `mg_core_tests` and `midigenesis` (agent-ninja-release).
2. `ctest --preset agent-ninja-release -R "^mgl\.compile\.no_silent_recorded_only$"` passes.
3. `midigenesis mgl validate plan.mgl --json` on a plan with `TRACK ARP { ENGINE arp_up; FOLLOW TRACK BASS }` lists
   the warning `mgl.compile.no_effect` at `/tracks/<i>/follow` and exits 0.
4. `ctest -R "^(mgl\.|core\.r6_mgl_version_corpus)"` passes (notes unchanged).
