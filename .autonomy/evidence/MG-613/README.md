# MG-613 evidence: Song craft research register

Docs-only feature (owner speed rules 2026-11-30: no native build; Python checkers plus the governance/docs suite).
Base revision 37ce0575 (branch feat/mg-613-research-register, warm slot 7).

| file | what | result |
|---|---|---|
| red-phase.log | checker before the note existed | exit 2 (cannot read note), as expected |
| checkers.log | round5_research_check.py, --self-test, research_check.py | 32/32 features, 29 new sources cited, 15 lab documents, 0 defects; 20/20 mutations rejected; register OK 641 sources |
| cmake-configure.log | `cmake --preset windows-msvc` to register the new tests | exit 0 |
| ctest-governance-docs.log | `ctest --preset windows-msvc-release -R "^(governance|docs)\." -j 16` | 95/100 pass; docs.round5_research_mg613 and docs.round5_research_negative pass |

The 5 failures (governance.workspace_fault_oracle, governance.workspace_sqlite_oracle,
governance.workspace_envelope_oracle, docs.check, docs.check_negative) launch native Release binaries
(`midigenesis.exe` and the workspace oracle programs) that do not exist in this slot: `build/windows-msvc/Release` was
never built here (WinError 2 / "tool not found" in the log). They do not read any file this feature changes; the lead
gate on a built tree runs them.

Source verification: each of S1100..S1128 was read once with a read-only page fetch on 2026-12-02 (arXiv abstract
pages, PLOS, Cambridge Core, OUP, Utrecht and UvA repository records, Crossref, GitHub, CMake, Hugging Face, Claude
Platform and Diataxis documentation). No downloads were kept; two ISMIR PDFs returned binary content and were not used
(their metadata came from the repository records). No provider calls, no listening, no user research.
