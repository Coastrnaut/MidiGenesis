# MG-355 Portable transcript option: evidence

Source base: source-revision.txt (the feature commit follows it). Host: owner's Windows 11 development machine, MSVC +
Qt 6.11.1 (QSQLITE). Light-check policy: Release build + targeted ctest, Qt-free core build + core ctest; Debug not
built here.

| Log | What |
|---|---|
| red-phase-build.log, red-phase.log | updated core check and the new Qt test built against the MG-353 code and failing (0/2) |
| build-release.log | Release build, /W4 /WX clean, exit 0 |
| ctest-release.log | Release ctest `workspace|sqlite|ws_|studio_backup|transcript|ux.|governance|docs|research`: 158/158 passed |
| test_workspace_portable_transcripts-output.txt | QtTest output (4 passed incl. init/cleanup) |
| core-build.log, core-ctest.log | Qt-free core-only build and `workspace|transcript` core tests: 48/48 passed |

What the tests show (real SQLite; a test-only keyed transform stands in for the Windows-account-bound DPAPI
protection; key A = the original account, key B = another machine or account). A song with 8 edits and one stored
transcript was exported with the default policy and with the explicit keep-protected policy. Default archive: the
manifest says excluded, no transcript marker, ciphertext or plaintext occurs anywhere in its bytes; imported into a new
folder the song opens through the workspace service and every version is read without any cipher; no transcript rows
and no transcript settings exist there. Keep-protected archive: the manifest says protected; the ciphertext occurs, the
plaintext never; after import the song opens and every version reads without any cipher; the stored ciphertext equals
the source byte for byte; opening the transcript with key B is refused (`ws.transcript.decrypt`) and the song is still
fully readable; with key A it opens (the ciphertext is intact). The live song keeps its transcript after both exports.
The core check now accepts the keep-protected policy (it fails later only because the memory store has no snapshot
format). No export path takes a cipher; there is no readable policy.

Limitations: real DPAPI ciphertext was not moved to a second machine or account; the portable encryption design is
deferred and needs owner approval (docs/round3/research/mg-355-portable-transcripts.md).
