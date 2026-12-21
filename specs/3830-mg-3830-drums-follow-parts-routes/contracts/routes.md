# Contract: drums that follow the parts, tool and window

## Tool `song.compose_draft`

- New optional input `drums_follow_parts` (boolean). `false` is the same as leaving it out, also for the song's title.
- `true` composes the requested song with the rule. With no other song field it is the reference song with the rule, named after its style.
- Output: same fields. With the rule on, `note` ends with ". The drums follow the other parts (drums_follow_parts)."
- Permission, draft branches, zero provider calls: unchanged.

## Window

- *Generate > Compose...* has the check box "Drums follow the other parts" (object name `wizardDrumsFollowParts`), off when opened.
- On: the song's stored request has `"drumsFollowParts": true`, whether the plan was made offline, by a local model or by the cloud model, and also when a model's plan was replaced by the offline plan.
- Off: the stored request has no such key.
