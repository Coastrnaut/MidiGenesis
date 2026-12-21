# Quickstart: MG-2005

Build: target `mg_repo_check`. Run:

`ctest --preset agent-ninja-release -R "^governance\.architecture"`

Expected: `governance.architecture`, `governance.architecture_negative` and `governance.architecture_indirect` pass. Lines:
[contracts/indirect-findings.md](contracts/indirect-findings.md).

## Results (2026-12-21, slot 1, merged with the batch D branch)

- Planted cases: `architecture indirect: OK (12 planted cases)`; the full self-test, former cases included:
  `architecture self-test: OK (62 cases)`.
- Present repository (SC-003): **0 indirect violations**, 19 notes, `architecture clean (15238 source files, 24 rules, 8 ADRs,
  648 linked targets)`. All notes belong to rule `wscli-no-gui-network` and come through three includes that the rules
  already approve:
  - `src/cli_ws/factory_host.cpp:22`, factory_cli_route.h: 1 note (cli_studio_route.h).
  - `src/cli_ws/studio_host.cpp:53`, provider_factory.h: 12 notes (claude.h, claude_cli.h, consent.h, llm.h, payload.h,
    netpolicy.h and one QtNetwork header).
  - `src/cli_ws/studio_host.cpp:54`, providersettings.h: 6 notes (claude.h, consent.h, credentials.h, llm.h, netpolicy.h).
  So the workspace command line reaches the provider headers through approved ones; no allow-list was changed.

- Fail check (SC-002): with the walk, the conditional links and the aliases switched off,
  `governance.architecture_indirect` fails: 8 of the 12 planted cases are not found (the others are three
  allowed cases and the plain helper target, which the check already followed).
  Restored, it passes with `governance.architecture`, `governance.architecture_negative` and
  `docs.guide_developer_architecture` (SC-004).
