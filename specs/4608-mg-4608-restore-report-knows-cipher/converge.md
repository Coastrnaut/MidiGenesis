# Converge (first look, the builder's own): MG-4608

Date 2026-12-24. Commit: feat/t1-repairs-b d22cf2e2c4, slot-4 (Windows, DPAPI available). Log: MidiGenesis-tmp/t1-build-logs/repairs-final.log (99/99 at d22cf2e2c4).

| Item | Entry point | Test (exact ctest name) | State |
|---|---|---|---|
| FR (restore counts with this platform's cipher) | src/cli_ws/ws_cli.cpp:974-977 (`makePlatformTranscriptCipher`) | `backlog.mg_4608.restore_counts_protected` (backup folder and .mgarchive, text and --json: "protected, cannot be opened here: 1") | passes; red with planted-4608-no-cipher, -exit-code |
| FR (same scheme counts only when it opens and holds MGTX1) | src/workspace/archive_open_report.cpp:43-49 | `backlog.r8_262.ac01` (archive_open_report_check, header-less same-scheme case) | passes; red with planted-4608-skip-magic, -skip-decrypt |
| FR-004 no plain text | ws_cli.cpp (decrypts in memory only) | `backlog.mg_4608.restore_counts_protected` (stdout, stderr and restored folders searched) | passes |

Open: T001 (read), T007 (damaged-store case not written), T009 (README restore row read: it names no counts, left as it is),
T012 for planted-4608-print-text (not made), T011 outside converge. The test stand-in cipher uses scheme test-only-v1, the only
other scheme the store keeps (store.cpp:901).
