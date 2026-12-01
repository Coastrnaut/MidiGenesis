# Research: MG-576 Privacy and security guide

Read-only inspection of main (2026-12-01). No external sources needed; S960..S969 unused.

## Inspected

| Topic | Where |
|---|---|
| Data flow and layer order | `include/midigenesis/qt/provider_factory.h` (chain comment), `docs/guides/provider-operations.md` |
| Redaction, raw media | `include/midigenesis/ai/privacy.h`, `src/ai/privacy.cpp` (`privacy.raw_media`) |
| Context minimization | `include/midigenesis/ai/context_scope.h`, `tests/unit/test_context_minimization.cpp` |
| Response isolation | `include/midigenesis/ai/response_isolation.h`, `tests/unit/test_response_isolation.cpp` |
| Workspace transcripts | `include/midigenesis/workspace/transcripts.h`, `include/midigenesis/qt/transcript_cipher.h`, `tests/qt/test_transcript_dpapi.cpp`, `tests/gui/test_transcript_controls.cpp` |
| Older transcript files | `include/midigenesis/qt/transcripts.h`, `tests/qt/test_privacy_payload.cpp` |
| Archive/backup exclusions | `include/midigenesis/workspace/archive.h`, `backup.h` (`includeTranscripts`), `workspaceExportExclusions` |
| Credentials | `include/midigenesis/qt/credentials.h`, `include/midigenesis/qt/keyfile.h`, `tests/qt/test_credentials.cpp` |
| Audit | `include/midigenesis/ai/audit.h`, `include/midigenesis/workspace/provider_audit.h` |
| Threat register | `docs/security/threat-register.json`, `scripts/threat_check.py` (test discovery reads only `CMakeLists.txt` and `tests/{unit,qt,gui}` stems) |

## Decisions

1. **Extend the register, not a new model.** T26..T32 appended; each mitigation `implemented` with existing tests.
   Rationale: one threat model (MG-144) and its generator. Alternative: separate Round 3 threat file (rejected:
   competing authority).
2. **threat_check discovery.** Also scan `tests/*.cmake` for `add_test(NAME` and every `mg_add_qtest(name` in any
   scanned file; `stem::function` resolves through `tests/{unit,qt,gui,workspace_qt}/<stem>.cpp`. Rationale: most
   Round 3 tests live there; without it the register cannot cite them. Existing negative tests stay valid.
3. **New threats** (STRIDE, area):
   - T26 I secrets-logs: transcript text at rest in a workspace read by another account or left in plaintext.
   - T27 I filesystem: archives, backups or exports leak transcripts or credentials.
   - T28 E provider-endpoints: reopening or resuming triggers requests or re-authorizes consent.
   - T29 D provider-endpoints: duplicate charges or overspend across restarts and concurrent chains.
   - T30 E tool-calls: in-app role tools let a model change the song, write main or call tools not offered.
   - T31 R secrets-logs: workspace audit of provider exchanges missing, editable by the app or holding text.
   - T32 I prompts: more of the song than the selection (private tracks, metadata, raw media) is sent.
4. **Guide alignment rule.** `## Threat model alignment` table; each row's tests must be in the register for that ID;
   all T26+ IDs plus T09, T10, T11, T25 must appear.
5. **Retention rule.** Phrase list from the spec clarification; qualifiers "not", "can remain", "may remain",
   "cannot reach".
6. **Open threats.** T01 and T20 have planned mitigations naming MG-150; the guide lists them as open and does not
   change them (outside this feature's scope).
