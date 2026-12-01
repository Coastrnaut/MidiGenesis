# Research: MG-315 Evaluation protocol

All sources read 2026-11-30 (read-only fetch); full entries in `docs/research/sources.json` (S410..S413).

## R1 Accessibility thresholds
- Decision: use WCAG 2.2 (S410) SC 1.4.3 (4.5:1 text, 3:1 large), 1.4.11 (3:1 non-text), 1.4.1 (not color alone),
  2.1.1 (keyboard), 2.4.7 (focus visible), 2.4.11 (focus not obscured) as desktop design targets.
- Rationale: named in autocreator.md section 3; widely used numeric targets.
- Alternatives: Windows high-contrast guidance only (no numeric ratio); rejected as primary.
- Limit: WCAG targets web content; applied to a desktop app as targets, never as a conformance claim.

## R2 Narrator procedure
- Decision: owner Narrator walkthrough uses documented commands from the Microsoft Narrator guide (S411):
  start with Ctrl + Windows + Enter, Narrator key Caps Lock/Insert, scan mode Narrator + Space.
- Alternatives: Accessibility Insights for Windows automated scan (S412) as automation evidence class.

## R3 Optional human session method
- Decision: thinking-aloud (S413) for the optional consenting session; small n, observational, no statistics.
- Rationale: cheap, qualitative; source itself states it does not support statistical claims.

## R4 Evidence wording guard
- Decision: dedicated phrase list (e.g. "participant study", "user study", "users preferred") rejected outside
  the `## Forbidden wording` section; performed records need date, revision, performer role, evidence class.
- Alternatives: reuse `scripts/round3_research_check.py` from the unmerged MG-304 branch; rejected to avoid a
  cross-branch dependency (lead may consolidate later).
