# Research: MG-4951

- Decision: count by the mark, not by the state. Rationale: the legend explains the marks, so one rule serves both. Alternative: a list of
  states of its own; it could drift from the legend.
- Decision: numbers after a colon. Rationale: true for 0, 1 and many without word forms. Alternative: "1 will continue, 2 wait"; needs
  plural rules in each language.
- What Resume does (src/orchestration/session_controls.cpp `SessionControls::resume`): it resumes the session and records the start; an
  uncertain task stays uncertain (test_resume_choice `resumeSendsNothingAgain`).
