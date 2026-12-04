# RP-178 status

State: done (2026-12-04); engineering accepted the placements (chores and MG-828..MG-835 / R6-252..R6-259), recorded in summary.md.

Outputs (docs/lab/eng-support/bug-audit/)
- BRIEF.md: auditor rules (offline, mock providers, off-screen windows, 120 s limit, scratch profiles, one file each)
- area-1-first-run.md .. area-8-docs.md: 103 verified findings (1 blocker, 29 major, 55 minor, 18 polish; F2-03 merged
  into F6-02), 28 leads, flows walked per area; area-7-coverage.md maps 118 documented flows (99 covered, 15 partial, 4 none)
- verification.md: lead re-run or trace of all 31 auditor blocker/major findings (29 confirmed, 1 merged, 1 downgraded,
  0 withdrawn; area 5 by an independent verifier plus a lead spot-check), lead finding F7-03, coverage addendum
  (117 failure/edge flows from areas 1-6 and 8: 45 covered, 56 partial, 14 none)
- summary.md: counts by area and severity, blocker/major table with placements, minor/polish table, coverage, leads,
  "easy for end users" friction, handoff record

Handoff
- 2026-12-04: studio --help/--version and --profile (chore/studio-help-flag, accepted); all other verified findings sent with
  placements (14 chores now, 17 findings in 7 proposed Round 6 groups A-G, 73 minor/polish as per-area chore lists)

Checks
- Finding fields: every `### F` block has Impact, Reproduction, Expected, Actual, Location, Fix, Acceptance test, Dedup
  (6 polish fields in area 6 completed by the lead from the auditor's reproductions, marked "lead completion")
- Quality gate scan: 0 wording hits, 0 secret hits
- Scope (first-parent commits on research/paper since 090a03a2~1; src/tests files in the range came only from the main merge of 7ab065e2): changes only under docs/lab/eng-support/bug-audit/, specs/rp-178-end-user-bug-audit/, docs/lab/paper/ledger.json
  (plus the separate MG-665 paper commit efd02e1d); no product, build, test or spec change; no network, provider or spend
- Checklists: 0 unticked
- Incident: the lead's first probe ran `midigenesis_studio.exe --help` without the off-screen setting; it opened the start
  dialog on the owner's desktop (PID 74780; the process had exited by the time it was found). The studio keeps settings in HKCU\Software\MidiGenesis
  and has no profile switch (F1-08), so that run may have touched the owner's settings; not verifiable afterwards.
