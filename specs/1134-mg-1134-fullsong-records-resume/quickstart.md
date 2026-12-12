# Quickstart: FS-C fullsong records and resume

Prerequisite: a branch containing MG-1127 and this feature, built with the agent Ninja Release preset.

1. Mock slots (always, offline, 0 sends), through the test token:
   `ctest --preset agent-ninja-release -R "^fullsong[.]fsc_" --timeout 900`
   Expected: `fsc_resume`, `fsc_result_fields`, `fsc_kept_song`, `fsc_qualify_mock` pass; `fsc_qualify_local` reports
   skipped.
2. Local Qwen qualification (by hand, only when LM Studio is free and serving a model on 127.0.0.1:1234):
   set `MG1134_LOCAL_QUALIFY=1` and run `ctest --preset agent-ninja-release -R "^fullsong[.]fsc_qualify_local$" -V`.
   Expected: pass, with every request to 127.0.0.1, one kept `.mid` per variant, and the resume sending no request
   twice. Keep the log as the feature's local evidence.
3. Spot check a record: `result.json` of a mock run has `generation.status` and `final.song_kept`; the checkpoint's first
   line is `{"event":"settings",...}` with no path in it.
