# Data model: MG-3830

No new stored data.

| Item | Where | Default | Rule |
|---|---|---|---|
| `drumsFollowParts` | song request (MG-2073) | false | written in a stored request only when true |
| `drums_follow_parts` | input of `song.compose_draft` | false | true or false; anything else is refused by the input check |
| "Drums follow the other parts" | composition dialog | off | not remembered between openings |
