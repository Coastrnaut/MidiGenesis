# MG-299 owner decisions, 2026-11-30

Owner decisions on the open packaging and licensing decisions OD-1..OD-5 of
`docs/licenses/packaging-review.md`, given in chat on 2026-11-30 and applied as recorded here. No further approval is
implied by this record. License facts, not legal advice.

| Decision | Owner decision (2026-11-30) | Applied result | Evidence |
|---|---|---|---|
| OD-1 LGPL corresponding source (Qt 6.11.1, FFmpeg n7.1.3), claim DC-05 | Written offer | Written-offer section added to `docs/licenses/THIRD_PARTY_NOTICES.md` (at least three years from the last distribution of the binary, any third party, complete corresponding source of the exact versions, no more than the cost of physically performing distribution, requests by an issue at https://github.com/Coastrnaut/MidiGenesis; no e-mail or postal address). `scripts/distribution_check.py` now requires the section and each element and refuses any e-mail address in the notices. DC-05 verified. **Counsel review is still advised before public release.** | notices; `distribution-check.log` |
| OD-2 Visual C++ runtime, claim DC-06 | Verify, then ship | Official Visual Studio 2026 distributable-code page read once (S200): files within `VC\redist` and subfolders may be distributed unmodified with a program, `debug_nonredist` excluded. All 8 shipped CRT DLLs are byte-identical to `VC\Redist\MSVC\14.51.36231\x64\Microsoft.VC145.CRT`. DC-06 verified. | `od2-crt-provenance.log`, S200 |
| OD-3 Qt third-party attribution coverage, claim DC-15 | No owner choice given; reversible default applied (compare, verify if complete) | Compared the deployed Qt modules and plugins (staged package manifest) with the local Qt 6.11.1 documentation: the shipped overview (byte-identical to `licenses-used-in-qt.html`) lists 59 of 62 attribution pages of the deployed modules; the 3 unlisted (Gradle wrapper, extra-cmake-modules, KWin cmake modules) are build-system or Android items. **Gap:** the overview carries name, version and license name only; the copyright notices and license texts are in the per-module pages, which are not shipped. DC-15 stays open. | `od3-qt-attribution-coverage.log` |
| OD-4 v0.1.0 tag and release (MG-135), claim DC-18 | Hold for now | DC-18 is `on-hold`: no tag, no release, no publication. Revisit after MG-301, the clean Windows Sandbox install test (DC-17) and OD-1/OD-2; OD-3 must also be closed. Distribution stays on hold. | this record |
| OD-5 Naming the local model, claim DC-19 | Name as a tested example | Official model card https://huggingface.co/Qwen/Qwen3.8-27B read once (S201): license apache-2.0. `docs/guides/provider-operations.md` and `docs/guides/api-mcp-setup.md` say any OpenAI-compatible local server works and that `qwen/qwen3.8-27b` in LM Studio was tested (MG-128, MG-181), with that license and the link. DC-19 verified. | S201, guides |

Network use for this record: two pages read, read-only (learn.microsoft.com; huggingface.co, whose model card was
queried twice within the fetch tool's 15-minute cache). No downloads, no API calls, no other hosts.
