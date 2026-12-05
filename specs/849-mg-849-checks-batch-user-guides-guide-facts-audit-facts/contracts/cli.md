# CLI contract: MG-849 subcommands

All: exit 0 OK, 1 defects or failed planted case, 2 unreadable input, missing tool or catalogue, or usage error.
`--root DIR` defaults to the repository root found from the current folder.

| Command | Output on success | Replaces |
|---|---|---|
| `mg_repo_check guide-facts --guide NAME [--text FILE]` | `guide facts NAME: OK (F facts, C codes, L links, P paths)` | `python -I scripts/guide_facts_check.py --guide NAME` |
| `mg_repo_check guide-facts --self-test` | `guide facts selftest: all 45 defects detected` | `... --self-test` |
| `mg_repo_check guide-facts --plant DIR` | `guide-facts: N planted texts written to DIR` | (parity only) |
| `mg_repo_check guide-audit-facts` | `guide audit facts: 17 checks, 0 defects` | `python -I scripts/guide_audit_facts_check.py` |
| `mg_repo_check guide-audit-facts --self-test` | `guide audit facts selftest: all 12 defects detected` | `... --self-test` |
| `mg_repo_check guide-audit-facts --plant DIR` | `guide-audit-facts: 12 planted roots written to DIR` | (parity only) |
| `mg_repo_check audit-fields` | `audit_fields_doc_check: OK` | `python -I scripts/audit_fields_doc_check.py` |
| `mg_repo_check audit-fields --self-test` | `audit_fields_doc_check: self-test OK` | `... --self-test` |
| `mg_repo_check song-album-guide --catalogue DIR [--guide PATH] [--write]` | `song album guide: S steps, C commands, T tools, M metrics, P presets checked; 0 defects` | `python -I scripts/song_album_guide_check.py --midigenesis ... ` |
| `mg_repo_check song-album-guide --catalogue DIR self-test` | `song album guide selftest: all 11 defects detected` | `... --self-test` |
| `mg_repo_check song-album-guide --plant DIR [--guide PATH]` | `song-album-guide: 11 planted guides written to DIR` | (parity only) |
| `cmake -DREPO_CHECK=<exe> -DROOT=<src> -DWORK=<dir> -DMIDIGENESIS=<exe> -DWS=<exe> -DMCP=<exe> -DWS_MCP=<exe> -DMETRIC_TOOL=<exe> [-DPROGRAM=metric_tool] [-DSELF_TEST=ON] [-DWRITE=ON] [-DGUIDE=<path>] -P tests/repo_check/r6-273/song_album_driver.cmake` | the check's output | the tool-starting part of `song_album_guide_check.py` |

Defect lines are those of the old scripts (`ERROR <file>:<line> <class>: <detail>`, `<F8-0N> <file> <detail>`,
`ERROR <detail>`, `<CLASS> <file>:<line> <detail>`).
