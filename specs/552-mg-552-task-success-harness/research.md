# Research: MG-552 Task success harness

- Decision: measure effectiveness as task completion and efficiency as interactions and time per goal (S930, ISO
  9241-11:2018 usability framework). Satisfaction is out of scope because no people take part. Alternatives:
  partial-credit success (rejected: the oracle is binary and partial credit invites judgement).
- Decision: report success as binary completion per run and the completion rate over runs (S931). Rationale: simple,
  comparable across later journeys.
- Decision: count physical operators the way KLM does (S430, S431: keystrokes including Shift, pointing, button
  presses) and reuse the MG-314 counters. Alternative: count only clicks (rejected: hides typing and shortcuts).
- Decision: deliver input through QTest event simulation on the real widgets (S432) on the offscreen platform.
  Alternative: UI Automation on a visible desktop (rejected: the owner works over Remote Desktop; no windows on
  screen).
- Decision: scripted numbers are labelled as automation and never compared with people; S931's success rates come
  from people attempting tasks, while automation only shows that a path exists and what it costs.
- Decision: gaps are recorded steps, not omissions, so later merges (MG-466, MG-481, MG-511) show up as gaps
  disappearing.
