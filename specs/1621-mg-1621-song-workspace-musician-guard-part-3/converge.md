# Converge (first look by the group-2 builder; the converge that counts is the lead's named reader, 5b)

Date 2026-12-24. Commit: the group-2 branch after 79590acdb1 (feat/group-2-song-folder). Outcome: first look, no gap in
code; one gap in the test's path (the check calls the library, not the command; see AC-1).

Entry point: `midigenesis_ws merge DIR --from B --into main [--apply] [--accept-semantic]`
(src/cli_ws/ws_cli.cpp:124 options, :2556 cmdMergeOrPromote, :2603 acceptSemantic, :2624 runMergeAction) ->
src/workspace/merge_action.cpp:159 runMergeAction, :96 staged report `semantic`, :298 commitMerge ->
src/workspace/selective_merge.cpp:2151 commitMerge, :2155 semanticFindings, :2134 joinKeysWithin.
The studio's "Merge from branch" reaches the same runMergeAction (ws_cli.cpp:2534 comment).

| Item | Code (from the entry point down) | Registered test (`ctest -N`, labels) |
|---|---|---|
| FR-001 every finding listed before apply | merge_action.cpp:96 | backlog.cap_0225.ac03_merge_waits_for_finding_approval (tier_gate) |
| FR-002 refused without approval, nothing stored | selective_merge.cpp:2158-2161 | same; core.r6_semantic_merge_scripted_approval (tier_gate) |
| FR-003 approval recorded (count and keys) | selective_merge.cpp:2162 | same |
| FR-004 whole keys and "+<m> more" within 2000 bytes | selective_merge.cpp:2134 joinKeysWithin | same (longMerge, 200 notes) |
| FR-005 stored projects replay unchanged | byte-identical when the keys fit (joinKeysWithin returns the full list) | core.r6_semantic_merge (tier_gate) |
| SC-001 | | backlog.cap_0225.ac03 smallMerge |
| SC-002 | | backlog.cap_0225.ac03 smallMerge |
| SC-003 | | backlog.cap_0225.ac03 longMerge |
| SC-004 planted faults | spec-handover/planted-1621-{unlisted,missing-key,half-key,wrong-more}.patch | red logs in spec-handover/MG-1621-plants-run-2026-12-24/ (4 of 4 red) |

Acceptance (research template):

```
PATH   command: midigenesis_ws merge SONG --from fifths --into main --apply   (then the same with --accept-semantic)
INPUT  a branch "fifths" adding a harmony part a fifth under the melody (parallel fifths)
SEES   a refusal (exit code not checked by any test yet) and "N semantic finding(s) need explicit approval (accept_semantic): <every key>"; with the flag, exit 0
STORED without the flag nothing; with it one version, scope "merge; accept_semantic=N: <keys>" (whole keys, "+m more")
KILL   n/a for the refusal; the approved commit is one store transaction (no partial version)
NOT    a clean branch: scope "merge", no refusal
TEST   backlog.cap_0225.ac03_merge_waits_for_finding_approval (gate tier) - calls runMergeAction/commitMerge, NOT the
       command: a gap against rule 1 of the template; the command path is covered by the MG-2974 merge tests only
```

Open: the command-level run of AC-1 (above) is not in this feature's test; the checklist boxes stay with the reader.
