# Contract: stale parts and proposals (MG-3050)

`studio proposals check` (read-only; `--input` or `--project`): every staged proposal, in staging order.

```json
{"schema": "mg.studio.proposals_check/1", "head": "rev_...", "count": 2, "admitted": 1, "stale": 1,
 "proposals": [{"proposal": "rev_...", "role": "bass", "state": "current|fits|stale|conflict|locked|unknown", "code": "", "detail": "", "proposal_base": "rev_..."}],
 "note": "..."}
```

State and code: current and fits: none; stale: `ws.proposal.context_stale` or `ws.proposal.semantic`; conflict: `ws.merge.conflicts`; locked:
`ws.merge.locked`; unknown: the error of the read. These are the codes with which `studio proposals accept ID --base OLDER --merge-stale` refuses.

Merge report (`studio branch merge`, `midigenesis_ws merge`, the tool `song.merge`): the optional field

```json
"stale_parts": [{"track": 3, "track_name": "Bass", "from": "draft", "kinds": ["chords"], "bars": [5, 6]}]
```

It is present only when at least one part is stale. The merge window shows "Look at these parts again: Bass, bars 5-6 (chords)."
Nothing else in the report changes, and no merge is refused for it.
