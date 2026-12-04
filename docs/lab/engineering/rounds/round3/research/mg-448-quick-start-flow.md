# MG-448 Quick-start flow: research notes

Round 3 research note. One new source (S801) and three registered sources (S607, S674, S368) inform MG-448; all are
recorded in docs/lab/engineering/research/sources.json and docs/lab/engineering/research/source-register.md.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S801 | Microsoft Learn, Naming Files, Paths, and Namespaces | Naming Conventions; Fully Qualified vs. Relative Paths; Maximum Path Length Limitation | Names must avoid reserved characters, control characters and device names (also with an extension) and should not end with a space or period; a path without a UNC prefix or drive-and-backslash is relative; the classic path limit is 260 characters. | Propose a valid folder name from the title and refuse relative, reserved or over-long targets before anything is created. | Let creation fail with a system error after Create song. | `core.composer_quickstart` folder-name and location tables |
| S607 | Microsoft, Windows desktop design guidelines: Wizards | Wizard pages and commit pages | Wizards suit infrequent multi-step tasks; the commit point is explicit and comes after a summary. | Four short steps (brief, provider, location, review); the workspace is created only on Create song. | One long form; creating on the first page. | `test_quick_start_wizard` cancel on each step |
| S674 | Nielsen Norman Group, Wizards: Definition and Design Recommendations | Recommendations | Keep steps few and self-contained, allow going back, show a summary. | Back/Next on every page; review page before creation. | Free navigation between all fields. | `test_quick_start_wizard` |
| S368 | SQLite, How To Corrupt An SQLite Database File | Network file systems; copying a live database | Network file systems and copying a live database can corrupt it. | Warn (not refuse) for network shares and synchronised folders; recommend archive export to move songs. | Refuse such locations; say nothing. | `core.composer_quickstart` warning table |

Decisions without an external source:

- The provider choice defaults to the offline native algorithms (constitution: offline default, no silent fallback);
  choosing a remote profile sends nothing until a later request asks for consent and budget.
- The pre-creation draft is kept in the per-user settings, so cancelling never loses typed text and creates no files.

Limitations:

- Folder checks are string rules plus existence facts; permission and disk failures are reported when creating.
- No usability study: automation shows behaviour, not that musicians find the wizard easy.
