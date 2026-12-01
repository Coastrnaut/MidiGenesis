# MG-567 Archive portability test: evidence

Source base: the MG-566 commit (the feature commit follows it). Host: owner's Windows 11 development machine, MSVC + Qt
6.11.1, other worktree builds running concurrently (builds at -j 6). Light-check policy: Release build + targeted
ctest; the feature changes no product code and nothing in the Qt-free core (new files: a Qt-free test-support header, a
helper tool and a QtTest).

| Log | What |
|---|---|
| build-red.log, red-phase.log | First build and run: the fixture's suggested note equalled the current note (ws.service.noop), a fixture error fixed by choosing another pitch |
| test_fault_archive_portability-output.txt | Final QtTest output (one MG-567 line) |
| build-release.log | Final Release build of the test and the helper |
| ctest-release.log | Targeted Release ctest (portability, archive export/import, portable transcripts, history portability, persistence end-to-end, governance, docs): 62/62 passed |
| core-check.log | Qt-free core-only configure + Release build + core ctest (fault_, archive): 4/4 passed (the new targets are skipped there) |
| analyze.md | /speckit-analyze report |

What the test did (all real files, real DPAPI, real processes; no network):

- Source song: 5 edits and an undo on main, a named version, an alternative branch with 2 edits, a guided session with a
  task, a stored MG-363 role candidate, a request-journal receipt (pending proposal), a provider audit row and a
  transcript protected with the real Windows DPAPI cipher. The vault refused to store transcript text that still held a
  fake key-like secret (ws.transcript.unredacted); the stored transcript holds redacted text only.
- Export with the default options (transcripts excluded): archive 495,478 bytes. The archive bytes contain neither the
  fake key, nor "sk-ant", nor the transcript plaintext, nor the first 32 bytes of the stored ciphertext, nor the source
  folder path (two forms), nor the user's home path (two forms).
- "Other machine": the helper `fault_portable_import` (links mg_workspace_qt only: no cipher, no credential store, no
  provider code) ran as a separate process with USERPROFILE, HOMEPATH, APPDATA, LOCALAPPDATA, TEMP and TMP pointing into a
  fresh folder, another working directory, a renamed copy of the archive, and a new target folder with spaces and
  non-ASCII characters. It imported through the MG-354 gates and printed its user profile (the new one), 0 transcript
  records and the canonical state.
- The canonical state (MG-356 fingerprint + MG-390 history manifest + canonical music of every version; 19,984 bytes) was
  byte-identical to the source's. The imported song opened read-only and read every version with no key; it names no
  source path. The source song was unchanged by the export and kept its own transcript.

Product outcome: no defect found.

Limits: no second computer or Windows account (owner-only real validation); DPAPI scope is the same user in both
processes, so independence from DPAPI is shown by absence (nothing protected travels, no cipher linked), not by a failed
decryption on another account.
