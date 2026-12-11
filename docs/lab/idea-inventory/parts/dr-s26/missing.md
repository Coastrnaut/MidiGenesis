# dr-s26 missing and partly-done ideas (b105 study design v6.8 and v7.0, pin f91f77541)

## Song generation loop (generate)
- R-IDEA-42602 (partly done): per-window N = 3 accounting, defect-only repairs and a repair turn that carries the previous draft verbatim are not in the fullsong loop; only the tool-loop iteration cap exists.
- R-IDEA-42611 (partly done): the refusal stop reason is parsed, but the no-repair stop and the "refusal-like text goes to repair" fixture are missing.
- R-IDEA-42612 (missing): no check that requests never carry elapsed or remaining time or remaining allowance, and no rule booking an in-flight request at the deadline as a deadline stop.
- R-IDEA-42626 (partly done): models-page script and capability fingerprint exist; no check that every request of both arms carries effort medium and the same thinking field.

## Musical checks on the exported MIDI (generate, export)
- R-IDEA-42604 (partly done): no silent-span rule (at least one note-on in every aligned 8-bar span) in the validator or the independent endpoint check.

## Provider reliability and recovery (recover)
- R-IDEA-42613 (partly done): deadlines are ledgered (MG-1079), but a per-request latency-timeout stop with no resend is not.
- R-IDEA-42614 (partly done): an Outage connection cause exists; the script-decided outage counter (3 consecutive transport or 5xx failures), status-feed branch and restart rule are missing.
- R-IDEA-42615 (partly done): retry-after is honoured; pacing from remaining-capacity rate-limit headers before each send is missing.

## Study method and registration (research, process)
- R-IDEA-42619 (missing): no brief grammar, isolated writer sessions or pre-seal copying and artist-imitation checks.
- R-IDEA-42620 (missing): no dev-round log and pass checker (one complete round on one binary, bug fixes only).
- R-IDEA-42622 (partly done): method 10 and the G3 and bounds report are not built (MG-1129 pending).
- R-IDEA-42631 (missing): no prefix-equivalence mock comparing capped and uncapped request prefixes.
- R-IDEA-42632 (missing): no dev-seed commit and reveal check.
- R-IDEA-42629 (partly done): limitation list and title rule exist only in the design; paper text not written.

## Repository hygiene (tooling)
- R-IDEA-42624 (partly done): .gitattributes keeps the h1-record folder LF but not agents-1210b/b105, so a Windows checkout of the design may not hash like its blob.
