# Contract: seam deviation 3 (MG-890)

This is the change the owner is asked to approve. It is applied only after that approval (tasks.md T001), first as
the deviation commit (contract wording plus entry without code map), last with the code map.

## What changes in the measure

`seam.cadence_at_boundary` and the per-boundary `cadence_subtype`, `cadence_scope` and `cadence_scope_flags` read the
MG-753 realised-notes cadence checker. Today the seam metrics run it with the MG-885 version 2 quantisation guard and
no voice separation, so songs whose chord tracks overlap are `diagnostic_polyphonic` and their boundaries are kept out
of E17 primaries. After deviation 3 the seam metrics also select `sep/1` (theory definitions version 2 V7; readings
RD-V2-6, R-890-1, R-890-2 in `specs/890-*/spec.md`): overlapping voice tracks are split into monophonic lines before
the cadence rules run, so those songs are judged on separated voices and come back in scope. Cadence rules stay theory
version 1 section 11 (`cadence_theory` "v1"). No other seam metric, window, key or consumer rule changes.

## seam-metrics.md wording (applied in the deviation commit)

1. Cadence row of the metric table: after "phrase ends derived from sections" add "; voice separation `sep/1` (theory
   v2 V7, deviation 3): overlapping voice tracks are split into lines before the checker's readings".
2. Paragraph "Cadence theory": add "Deviation 3 (MG-890) selects the version 2 `sep/1` voice-separation step only; the
   report states it as `cadence_voice_separation` ("sep/1"). The cadence rules stay version 1."
3. Consumer rule paragraph: add "With `sep/1` (deviation 3) no report is `diagnostic_polyphonic`; separated tracks are
   listed in `separated_tracks` of the cadence report. Research's census (default mode, MG-885 build) had 14 of 24 R6-004
   songs `diagnostic_polyphonic`; the E17 deviation log decides how E17 uses them."
4. Report paragraph (`seamReport`): add `cadence_voice_separation` to the listed fields.

The exact sentences may be shortened by the implementer; the four facts above must be present. The edited file's
sha256 is deviation 3's `new`.

## Deviation 3 entry (template)

```json
{
  "date": "<YYYY-MM-DD of recording>",
  "recorded_utc": "<ISO-8601 UTC of recording>",
  "reason": "MG-890: the MG-753 realised-notes cadence checker kept every song with an overlapping chord track in diagnostic_polyphonic (MG-753 FR-018 / M10, 'until MG-874 item 2 lands'); theory definitions version 2 V7 defines the sep/1 separation. The checker gains a voice-separation option (none by default and byte-identical; sep/1 splits each overlapping voice track into monophonic lines by pitch rank at each note's onset, RD-V2-6), and the seam metrics select sep/1 and record it as cadence_voice_separation. Cadence rules stay theory v1. Parameters fixed from the V7 text and the R6-004 plans only (research condition 1). Research no-peek audit passed on research/paper f78d630db (docs/lab/eng-support/redteam-verification.md, 'Seam deviation 3 (MG-890) no-peek audit'), cut-off about 2026-12-06T17:50Z<; rescan <commit> if recorded after 2026-12-07T17:50Z>.",
  "old": "<deviation 2 new, e4eceb151c429282057c0383a53d8635f60749a3a90ed7b81d7baa2f256e6333 on the MG-885 branch; use main's value>",
  "new": "<sha256 of the edited seam-metrics.md>",
  "e17_reference": "docs/lab/paper/v2/deviation-log.md (E17 row of 2026-12-06 'polyphonic scope': sep/1 returns the 14 songs to scope; research's deviation 3 note)",
  "approved_by": "owner, <approval date>: <owner's words and where given>; research no-peek audit research/paper f78d630db, cut-off about 2026-12-06T17:50Z",
  "code": { "<nine files of the measure>": "<sha256, CR removed>" },
  "fixture_reports_sha256": "<printed by core.r6_seam_metrics>"
}
```

`approved_by` and its date are filled in only from the owner's actual approval; until then no entry is written.
`code` and `fixture_reports_sha256` are added in the final commit; no other field changes after the deviation commit.

## Freeze script changes (same commit as the entry)

- The MG-885 pin `NOT _ndev EQUAL 2` becomes 3, message naming deviations 1, 2 and 3.
- New planted case: the real record with only deviation 3's owner approval replaced by a non-owner text fails against
  MG-760's start (2026-12-06T06:25:12Z).
- `tests/governance/CMakeLists.txt` pass expression: self-test count + 1.
