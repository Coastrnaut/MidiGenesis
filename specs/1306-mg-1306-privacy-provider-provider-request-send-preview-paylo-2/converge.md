# Outside converge: MG-1306

- Date: 2026-12-24
- Commit: 8d6b3e0d23
- Batch: groups-1378-g1 (decision 446, dialogue A, A3; group-brief 5b)
- Reader: outside converge sub-reader (built none of this feature)
- Outcome: **gaps** (9)

The work is in `buildScopedContext` (src/ai/consent/context_scope.cpp: chord withholding :240-253, statement :345, count :344),
`scopedContextFields` (:417, preview row) and `localExclusionMarkers` (:103-119). Callers outside that file and tests, searched in src/ and
include/:
- `buildScopedContext`: src/ai/bar_diff_request.cpp:125/136 (in `buildBarDiffRequest` :98) and src/ai/consent/excluded_bars.cpp:32/63 (in
  `excludedBars` :30). Neither `buildBarDiffRequest`, `sendBarDiff` (:185) nor `excludedBars` has any caller in src/gui, src/cli*,
  src/mcp or src/studio. The studio's payload inspector (src/gui/payload_inspector.cpp:118 `setExcludedBarsSource`, :148) is never given
  a source: `setExcludedBarsSource` has no caller.
- `scopedContextFields` and `localExclusionMarkers`: no caller outside context_scope.cpp and the test.
So no CLI command, MCP tool or studio window action builds a request or a preview through this code at 8d6b3e0d23.

| Item | (a) caller from a product entry point | (b) registered gate test (labels, result) | (c) promise text, checked? | Verdict |
|---|---|---|---|---|
| FR-001 no harmony claims for privately covered bars | not reached (context_scope.cpp:240-253 only via unreached bar_diff_request.cpp:125 / excluded_bars.cpp:32) | backlog.cap_0020.ac01_private_harmony_said_unknown (tier_gate, Passed); plants H1-H4 red | - | gap: not reached (privacy) |
| FR-002 fixed statement + count | not reached (:344-345) | same (Passed) | "Harmony of bars <a>-<b> is not shared: the harmony track is private. Do not assume chords for these bars." checked exactly (shared_fields_preview_check.cpp:231) | gap: not reached |
| FR-003 preview row | not reached (scopedContextFields :417 has no product caller) | same (Passed; :256) | "harmony: Harmony of bars ..." checked in test only | gap: not reached |
| FR-004 shared bars as today; overlap withheld whole | not reached | same (Passed) | - | gap: not reached |
| FR-005 local marker per private track | not reached (localExclusionMarkers :103 has no caller; no preview window shows it) | backlog.cap_0020.ac02_local_marker_never_on_wire (tier_gate, Passed); plant M1 red | "Private track '<name>': not sent (<n> notes)" checked (test :321); never shown to a person | gap: not reached |
| FR-006 marker never in request bytes | not reached | ac02 (Passed) | - | gap: not reached (holds trivially, nothing calls it) |
| FR-007 no private tracks: byte-identical | not reached | ac01/ac02 (Passed); T001's pre-change fixture never recorded (T001 open) | - | gap: not reached; baseline fixture missing |
| FR-008 built songs and stand-ins only | tests only | ac01/ac02 (Passed) | - | met |
| FR-009 requests built on the scoped context | no product request is built on it at this commit | - | - | gap: not reached |
| SC-001 0 chord claims, statement 1 of 1 | not reached | ac01 (Passed) | - | gap: not reached |
| SC-002 planted invented claim detected | - | ac01; plants H1-H4 red (group-logs/g1/plants-result.txt) | - | met |
| SC-003 private name 0 times sent, 1 time in preview | not reached | ac02 (Passed) | - | (counted with FR-005/006) |
| SC-004 planted marker copy detected | - | ac02; plant M1 red | - | met |
| SC-005 byte-identical without private tracks | not reached | ac01/ac02 compare against built text, no recorded pre-change bytes (T001 open) | - | (counted with FR-007) |

Gaps: 9 (FR-001..FR-007, FR-009 not reached; FR-007/SC-005 baseline fixture absent). Privacy (medium): the withholding and the local marker
protect no real send or preview today; whether a real Claude request carries a private harmony track's chords is decided by other paths,
not by this id.
