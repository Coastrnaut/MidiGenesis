# RP-177 status

State: done (2026-12-04).

Outputs
- docs/lab/eng-support/opportunities-a.md (generation, 6), -b.md (LLM agents, done earlier), -c.md (evaluation, 7 + 1
  Round 6 strengthening), -d.md (HCI, 6): theme files, each passing `check_opportunities.py --theme`
- docs/lab/eng-support/opportunities.md: 26 ranked OPP entries (25 Round 7 backlog proposals, 1 owner decision: OPP-24
  local-first cascade), dedup table against the 184 Round 6 features, constraint review C1-C6, Strengthens Round 6
  table (5 rows), rejected table (32 theme + 37 RP-176 notes), verification section, top-8 engineering handoff
- docs/lab/eng-support/tools/check_opportunities.py (theme and merged modes; wrapped field lines joined; 22 self-test cases)

Checks
- Merged checker: entries=26, new_entries=26, source_lines=70, quotes=76, handoff_tasks=8, failures=0 (PASS)
- Theme checker: A, B, C, D PASS
- Spot checks (T013): code lines song.cpp:183, panels.cpp:175, song_workspace_tools.cpp:106, calibration.cpp:210,
  smf.cpp:312 confirmed; source locators arxiv:2608.12426, arxiv:2611.10063, Nobile 2022 confirmed; lead re-checked
  smf.cpp:300-312 and time.cpp:28 (OPP-14) and panels.cpp/ai.cpp (sliders) and calibration.cpp:125-216 (twins)
- RP-176 input: 60 opportunity notes -> 1 own entry (OPP-14), 22 merged as pointers, 37 rejected with reasons
- Chores already with engineering (marked, not re-proposed): wizard sliders, calibration split v2, prompt-kit keywords
- Checklists: 0 unticked; tasks T001-T014 done
- git status: changes only under docs/lab/eng-support/ and specs/rp-177-engineering-opportunities/ (tree 4a42aaf7)
