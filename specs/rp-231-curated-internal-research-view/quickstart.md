# Quickstart: RP-231

> **PARKED until rc.2.** Nothing in this file is carried out before rc.2 and the owner's Wave 0 activation; this
> feature is never deleted or archived in a documentation restructure (owner 2026-12-10 18:11 and 18:19 EST).

While parked, the only check is: every implementation task in tasks.md is unticked and marked "blocked: parked until rc.2".

After unparking, each check below must pass:

1. Every link target exists in the checkout at its commit, checked without network.
2. Every link target is research-owned per RP-189.
3. The allowlist draft holds 0 private or sealed paths.
4. The amendment text has old wording, new wording and basis.
5. No research file was moved or copied.
6. `git status --short` shows only this feature's new files.
