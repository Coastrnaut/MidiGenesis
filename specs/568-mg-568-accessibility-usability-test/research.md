# Research: MG-568 Accessibility usability test

No new external sources: the feature reuses the sources already registered for the evaluation protocol and the
accessibility review (S410 WCAG 2.2, S411 Narrator guide, S412 Accessibility Insights, S413 thinking aloud, S783/S784
contrast themes, S785). Decisions below rest on the repository's own tests and documents.

## D1 Soft per-step checks instead of stop-at-first-failure

- Decision: each step records pass/fail and the run continues; dependent steps report "blocked by".
- Rationale: "failures tracked" needs the whole failure set, not the first failure only.
- Alternatives: one Qt Test function per step (shared window state makes ordering fragile); QVERIFY chain (hides later failures).

## D2 Register in the evaluation document, read by the test

- Decision: one Markdown table is the single authority for known failures; the test fails on drift in both directions.
- Rationale: one place for people and tools; stale "open" entries are caught.
- Alternatives: a JSON file next to the test (two authorities with the document); QEXPECT_FAIL in code (invisible to the owner).

## D3 Command palette for unbound commands

- Decision: Ctrl+K, type, Enter.
- Rationale: documented keyboard path in both shells (MG-401) that runs the same QAction as the menu; menu pop-ups
  under the offscreen platform do not represent Windows menu behaviour.
- Alternatives: Alt access keys (offscreen menu routing unreliable); triggering QAction directly (not a key event).

## D4 Offscreen platform

- Decision: offscreen, like every studio GUI test (owner works over Remote Desktop; no windows on screen).
- Limitation: offscreen key routing matches Qt widget behaviour, not native Windows UI Automation or Narrator; the
  owner keyboard-only pass (KB1) on the real platform stays pending.

## D5 Reject step

- Finding before implementation: the MG-454 approval inbox panel exists in the source tree but is not added to either
  window ("Not docked yet"), and the composer workbench has no reject control. Decision: KJ-18 checks for a reachable
  reject control for the reviewed proposal and is expected to fail and be tracked against MG-454.
