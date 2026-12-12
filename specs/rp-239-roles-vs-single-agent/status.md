# Status: RP-239 (superseded; children RP-331, RP-332)

Outcomes: docs/lab/paper/findings/RP-239-outcomes.tsv (42 lines, keys match the findings table)

| Outcome | All | RP-331 | RP-332 | dropped |
|---|---|---|---|---|
| closed | 14 | 6 | 7 | 1 |
| proposed | 2 | 2 | 0 | 0 |
| reopened | 0 | 0 | 0 | 0 |
| owner | 26 | 26 | 0 | 0 |
| total | 42 | 34 | 7 | 1 |

## Proposed asks (to engineering, new MG ids)

- Ask A (RP-331, R-IDEA-4131): single-agent arm option in the session coordinator (src/orchestration/coordinator.cpp:455-492), same role split in one provider loop under the same session limits; offline mock-provider acceptance test.
- Ask B (RP-331, R-IDEA-31678): offline uncoordinated-roles arm (plan dropped, independent seeds or briefs), arm named in the run log; offline byte-identical acceptance test.

## Owner questions

- Q1 (RP-331, 25 rows): approve a cap (USD, key and lane) for the registered matched-budget Claude run: arms A role pipeline, B single agent with the same split, tools and limits, C uncoordinated roles, after asks A and B land?
- Q2 (RP-331, 1 row): approve LM Studio time (0 USD) for a local Qwen copy of the Q1 design?

## Proposed ledger status per child (research does not edit ledger.json)

- RP-331: blocked. Acceptance needs a registered matched run with arms A, B and C; no recorded run exists, arms B and C need asks A and B, and the paid or local run needs Q1 or Q2. Analysis parts done: matched design (research.md R6), contrary literature check (R4), owner questions.
- RP-332: pass (information only). Gatekeeping per role profile is reported from the code: the reviewer withholds only by rule; the critic, analysts and coordinator propose nothing; the 14 proposing roles lose proposals only past the logged per-role cap. Fixed shares were compared with adaptive allocation analytically: the product passes unused calls to later roles, so only the per-role cap is fixed, and a measured comparison is not worth a new allocator at 4 calls per session. A measured per-role withholding rate comes from the Q1 run log if Q1 is approved (reopen condition recorded).

## Rules

docs/lab/paper/rules/RP-239-roles-vs-single-agent.md: 13 rules, 12 checklist items, prompt guidance; 5082 bytes.

## Last commit

Analysis complete at e3b45cdbf (converge); this status update is the next commit on research/rp-239, local only
(not pushed, per the branch-cap rule).

## Converge report (each child against its acceptance line)

- RP-331. Acceptance: "A registered matched run (offline or approved cap) compares role agents, a single agent with
  the same partition, tools and budget, and uncoordinated roles, measuring cross-part coordination." Not met: no such
  run exists, and arms B and C need asks A and B first. Done: the design (research.md R6), the literature check (R4) and
  owner questions Q1 and Q2. Proposed status: blocked.
- RP-332. Acceptance: "Gatekeeping rate per role profile reported; fixed shares compared with an adaptive allocator
  under one cap." Met from the code, not from a run: withholding is reported per profile (rule-based reviewer, 6
  non-proposing roles, a logged per-role cap for the 14 proposing roles), and fixed shares are compared with adaptive
  allocation analytically (unused calls already pass to later roles). Proposed status: pass, information only. A
  measured rate needs the Q1 run log.
