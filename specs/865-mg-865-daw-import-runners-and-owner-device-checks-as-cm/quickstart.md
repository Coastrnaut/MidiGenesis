# Quickstart: validate MG-865

Prerequisites: `cmake --preset windows-msvc`, Release build of `mg_repo_check` and `mg_owner_standin`.

1. `ctest --preset windows-msvc-release -R "^(governance\.owner_scripts|governance\.owner_scripts_selftest|governance\.r6_owner_tools_cmake)"`
   -> 3/3 pass.
2. Dry runs (start nothing, write nothing):
   - `cmake -DDRY_RUN=ON -P cmake/owner/gpu_console_check.cmake` -> `gpu-console-check: DRY RUN OK`
   - `cmake -DDRY_RUN=ON -DKIND=virtual -DROUND_TRIP=ON -P cmake/owner/midi_device_check.cmake` -> `midi-device-check: DRY RUN OK`
   - `cmake -DDRY_RUN=ON -DREAPER=<reaper.exe> -DJOBS=<jobs.tsv> -DOUT_DIR=<dir> -P cmake/owner/reaper_import.cmake`
   - `cmake -DDRY_RUN=ON -DACTION=stage -DOUT_DIR=<dir> -DINPUTS=<inputs> -DPROJECT_DIR=<new dir> -P cmake/owner/ableton_import.cmake`
3. `git ls-files "scripts/owner/*.ps1" "scripts/daw/*.ps1"` -> only `scripts/owner/hyperv-clean-vm.ps1`.
4. Parity: `.autonomy/evidence/MG-865/parity.md`; `ctest-names.diff` empty.
