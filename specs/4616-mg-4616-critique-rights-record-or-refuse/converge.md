# Converge (first look, the builder's own): MG-4616

Date 2026-12-24. Commit: feat/t1-repairs-b d22cf2e2c4, slot-4, local stand-in server only. Log: MidiGenesis-tmp/t1-build-logs/repairs-final.log (99/99 at d22cf2e2c4).

| Item | Entry point | Test (exact ctest name) | State |
|---|---|---|---|
| FR (record before the grant and the send) | src/cli/studio/studio_critique.cpp:224-227 (`appendSongRecord`) | `cli.studio_critique.local_qwen` case 9 (line count at the request, route, song_key) | passes; red with planted-4616-no-record, -write-after-send |
| FR (failed write refuses, nothing sent) | same; error `send.rights_record_failed` | same, directory named send-rights.jsonl: zero requests and connections | passes; red with planted-4616-error-ignored |
| Exit status of that refusal | src/cli/studio/studio_core.cpp `exitCodeFor` | same case, exit 8; the number alone in studio_core_check.cpp | was 3 (a file error) until 2026-12-31; 8 since, as spec.md asks. Not built yet |
| Dry run / own song / two runs | same | case 9, case 10 | passes |

Open: T001 (read), T007 (README sentence waits for the owner; old text kept), T008 (the whole CLI suite was not run, only the
critique tests). Plant logs: MidiGenesis-tmp/spec-handover/4616-plants-run-2026-12-24/.
