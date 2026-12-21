### 6.1 Q1-Q8 as frozen (inlined from v4 b87-study400-design-v4.md:537-544 and edge rules b98/part-4-endpoint.md:195-207)
| Id | Check (v4 component) | Edge rules (b98 part 4 §4, with R7 additions) |
|---|---|---|
| Q1 | Run integrity: normal end record, no unresolved uncertain request, no ceiling stop | Unresolved uncertain request, ceiling stop, halt, missing end record: Q1 = 0. (b98's "registered zero-token retry" clause is void here: retry none, §11.) Q1 rests on driver receipts and hashes: independence limited. Planted log truncation, duplicate-line and missing-end-record fixtures. |
| Q2 | Export identity | Exactly one export; sha256 equals the recorded hash; zero bytes or second export: Q2 = 0. |
| Q3 | Independent SMF parse (MG-1037/1038 oracle) | Format 1 only (format 0 fails); any PPQ incl. not divisible by 4; SMPTE division fails; malformed events fail. Velocity-0 note-on = off; every note-on closed on the same channel and pitch before its track's EOT; unmatched on fails; orphan off reported, passes. Exactly one EOT per track, at or after the last event; nothing musical after EOT. At one tick on one channel/pitch, off before on is valid; on before off is read as the abutting pair, never a zero-length note. Any SysEx fails Q3; unexpected meta events fail Q3; parser inert. CC, program change, pitch bend allowed and ignored. |
| Q4 | Tempo and meter | Tick-0 tempo = round(60,000,000 / BPM) +-1 microsecond; identical duplicate tick-0 tempo passes (reported); any conflicting or later tempo fails. 4/4 at tick 0; any other time signature fails; key signature and markers ignored. |
| Q5 | Span (length) | E = 32 bars x 4 x PPQ. Note-on at or after E, or note-off after E, fails; rests and tail inside E allowed. **Onset rule (§4) part of Q5.** |
| Q6 | Roles and tracks | Role map from the sealed manifest (role -> track index, channel), not names. Drums on channel 10 only; other roles one distinct non-percussion channel each; a role over two tracks/channels fails; conductor track only tempo/meter. Extra empty tracks pass (reported); extra non-empty track fails; required role empty fails. |
| Q7 | Section coverage | Boundaries from the brief; a required role with zero onsets in a section where the requirement table marks it required fails; marker text reported only. |
| Q8 | Note validity | Same-pitch overlap on one track/channel fails (drums exempt); two same-pitch notes with the same onset fail; zero-length notes fail; velocity 1-127; pitches in the role range table; drums in the frozen GM table; overlap and dangling notes reported separately. |
Every row has a positive and a negative planted fixture with hand-computed values and a second implementation for Q3-Q8
and Q10 (b87-study400-design-v4.md:590, b98/part-4-endpoint.md:190-191). An initiated song with no export, result file or required log: Q = 0.
- **[v6: M9; v6.1: RT-11; v6.3: ON; v6.5: OL]** 8-bar onset rule: **yes** (owner, 2026-12-10 17:50 EST, b136).
  Definition (b98 part 1 v5 §4, made exact, I): each aligned **onset span** j = 1..4 (bars 1-8, 9-16, 17-24, 25-32)
  has >= 1 note-on (velocity > 0, any role or channel) at a tick t, 32 x PPQ x (j - 1) <= t < 32 x PPQ x j (4/4); notes
  held from an earlier span do not count. One sentence states it in both arms' F16 text; NE5' checks it.
- **[v6.5: b140-F14, b141-3]** The onset rule is **part of Q5** (span; b98 part 4 §4 Q5 row "if kept": kept). It uses
  **raw ticks** (no quantisation, unlike Q7/Q9); PPQ = the SMF header division (an SMPTE division already fails Q3). It
  is a row of the **F16 hard-requirement table**, so the harness validation reports a violation as issue text **in both
  arms**, identically (§2, §9 rows 2, 5). One velocity-1 note in a span satisfies it; this is intended (the rule screens
  silent spans, not musical density). Fixtures: a note-on at 32 x PPQ x j - 1 counts for span j, not j + 1; a
  velocity-1 note satisfies its span; plus the v6.3 fixtures (§25 Endpoint).
