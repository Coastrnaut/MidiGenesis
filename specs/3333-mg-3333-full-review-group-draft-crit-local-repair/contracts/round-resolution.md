# Contract: round resolution in the reviewer dashboard (MG-3333)

`RoundResolution roundResolution(const Composition* before, const Composition* after, const CritiqueCitation& c, double deviationBefore, double deviationAfter)`
- before or after null: not resolved, "the round stored no version to compare" (caller passes the read failure reason when a version exists but cannot be read).
- Changed notes: ids only in before (removed), only in after (added), in both with different values (changed). A note is in the bars when its onset bar (1-based) in the version holding it is in [c.bar, c.bar + c.bars - 1]; for c.kind == "track" also its track name equals c.track.
- No changed note in the bars: not resolved, "the round changed no note in bars X-Y[ of track T]".
- |deviationAfter| >= |deviationBefore|: not resolved, "the deviation did not move toward the typical value (B to A)".
- Else resolved.

Dashboard: one entry per distinct citation key (metric, kind, track, bar); the first kept round that resolves it puts it in `resolved`, otherwise the first round's reason puts it in `notResolved`. Panel rows: state column "not counted as resolved", accessible text = `NotResolvedFinding::text()`.
