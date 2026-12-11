# Quickstart: RP-228

> **PARKED until rc.2.** Nothing in this file is carried out before rc.2 and the owner's Wave 0 activation; this
> feature is never deleted or archived in a documentation restructure (owner 2026-12-10 18:11 and 18:19 EST).

While parked, the only check is: every implementation task in tasks.md is unticked and marked "blocked: parked until rc.2".

After unparking, each check below must pass:

1. Each criterion names one fixture and one expected outcome.
2. The fixture folder holds at least three compatible and three incompatible files.
3. The criteria commit is older than the pilot commit.
4. The verdict has one line per criterion.
5. Research ran no build, CTest, docs tool or provider call.
6. `git status --short` shows only this feature's new files.
