# MG-315 Evaluation protocol: research note

Round 3 research note. Access date for every source: 2026-11-30 (read-only page fetches). The protocol itself is
[docs/lab/engineering/rounds/round3/evaluation/protocol.md](../evaluation/protocol.md); validate with
`mg_repo_check evaluation-protocol` (CTest `governance.evaluation_protocol`).

## Scope and non-goals

Scope: choose accessibility thresholds and assistive-technology commands for owner checks, a method for optional
consenting sessions, and the evidence classes that keep automation, owner walkthroughs and participant sessions
apart. Non-goals: no participant study (owner decision), no product code, no accessibility or usability result.

## Sources

| ID | Source | Verification | Used for |
|---|---|---|---|
| S410 | W3C, WCAG 2.2 Recommendation (12 December 2024) | official page (status block and six success criteria read) | contrast 4.5:1 / 3:1, non-text 3:1, use of colour, keyboard, focus visible, focus not obscured (A1..A4, A7) |
| S411 | Microsoft Support, Complete guide to Narrator | official page (landing page and chapter list read) | Narrator start command, Narrator key, scan mode (W7, A5, A6) |
| S412 | Microsoft, Accessibility Insights for Windows overview | official page (tool not downloaded or run) | optional automated FastPass and tab-stops test (A8) |
| S413 | Nielsen, Thinking Aloud: The #1 Usability Tool (NN/g, 2012) | official page | method and limits of the optional consenting session |

Full register entries (claim, locator, method, limitations, decision, alternatives, test) are in
[source-register.md](../../../../../../tools/repo_check/data/research/source-register.md).

## Method

Each page was fetched once, read for the sections listed in its locator, and paraphrased. Thresholds were mapped to
checks only where the source gives a testable criterion; anything that needs a person (Narrator announcements,
colour-independent meaning, keyboard path completeness) was assigned the owner-walkthrough evidence class, anything
computable to the automated class. The optional session method was chosen for its low cost and because its source
states it does not support statistics, which matches the "no generalised claims" rule.

## Design decisions

- WCAG 2.2 criteria are design targets for a desktop application, never a conformance claim (S410 limitation).
- Narrator steps cite only commands seen in S411; the exit command was not in the excerpt read and is not cited.
- Accessibility Insights (S412) is optional, installed only by the owner; its output is automation evidence.
- Thinking aloud (S413) is used only in the optional consenting session; results stay qualitative with n stated.
- The wording checker encodes the evidence-class rule so later reports cannot quietly upgrade automation or an owner
  walkthrough into participant research.

## Limitations

WCAG is written for web content; Narrator and Accessibility Insights documentation are living vendor pages without
update dates; the thinking-aloud article is practitioner guidance, not a controlled study. The checker detects known
inflated phrasings only; the lead's review of raw records remains necessary.

## Evidence status

No statement in this note is observed MidiGenesis user evidence. No walkthrough, accessibility check or session has
been performed for MG-315; all are pending.
