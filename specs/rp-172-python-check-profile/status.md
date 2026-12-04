# Status: RP-172 Python check profile

- **State**: complete (research; awaiting lead commit)
- **Date**: 2026-12-04
- **Deliverable**: docs/lab/eng-support/python-check-profile.md
- **Tools**: docs/lab/eng-support/tools/rp172_run.py, rp172_trace.py, rp172_hygiene_probe.py, rp172_report.py
- **Scratch (gitignored)**: out/eng-support/rp172/ (plain.json, *.prof, *.trace.json, summary.txt, tree_probe.json, ci/*.log)
- **Spec Kit**: specify, clarify (3 self-answered), plan, checklist (requirements 16/16, research 20/20 ticked, 0 unticked), tasks (15/15 done), analyze (0 critical), implement, converge
- **Key results**: 21/21 checks timed and profiled (repo_hygiene via the tree probe); seven root causes A-G; the governance.owner_scripts CI cause was the environment (Windows PowerShell 5.1 started under pwsh 7 inherits the PS7 PSModulePath), fixed by 483cd629 (passes in runs 47209348567 and 47223470819); total expected saving about 1,770 s serial and about 3 min per lead gate
- **Limitations**: measured under contention with a running gate; projections, not post-fix measurements; one quality_gate_negative case skipped (no MG_BUILD_DIR)
- **Product changes**: none; no MG ids
