# Quickstart: MG-2005

Build: target `mg_repo_check`. Run:

`ctest --preset agent-ninja-release -R "^governance\.architecture"`

Expected: `governance.architecture`, `governance.architecture_negative` and `governance.architecture_indirect` pass. Lines:
[contracts/indirect-findings.md](contracts/indirect-findings.md).
