# Quickstart: check MG-4205

Prerequisites: a Release build (shared drop or own slot), run from the slot root.

1. Build the test program (the drop already has it after the second shared round).
2. Run the feature's test and the guards of the touched area:

   ```
   cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -P cmake/build_token.cmake -- ctest --test-dir <build> -C Release -j 8 --timeout 900 -R "^core\.mg4205\.|^core\.r6_studio_song_|^core\.r6_studio_provider|^cli\.studio_provider"
   ```

3. Expected: `core.mg4205.cut_reply` prints `r6_studio_song_flow_check: OK`; the song flow, fallback and provider
   suites pass as before.
4. Planted faults (each must make `core.mg4205.cut_reply` fail): skip the stop-reason check in `dispatchProvider`;
   leave `received` out of the error result; leave `plan.replies` empty; skip the fence step; take a fence off around
   prose. See contracts/cut-reply.md for the expected values.
5. The two planted faults of FR-007 are patches in C:/GIT/MidiGenesis-tmp/spec-handover (each must make
   `core.mg4205.cut_reply` fail): `planted-4205-plain-error-silent.patch` (without `--json` only the error line, as the reader
   found it) and `planted-4205-later-error-loses-text.patch`.
