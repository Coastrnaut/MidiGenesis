# Data model: MG-179 Privacy and retention

## PrivacyPolicy (core)

| Field | Default | Rule |
|---|---|---|
| shareTitle | false | title included (still redacted) only when true |
| shareTrackNames | false | otherwise "<role> <n>" |
| maxContextChars | 8000 | 500..100 000; summary truncated with "[truncated]" |
| maxTurnChars | 20000 | per system prompt / turn |
| secrets | {} | exact strings replaced by `[secret]` |
| personalTerms | {} | whole-word, case-insensitive, length >= 3, `[personal]` |

## RedactionReport

`paths`, `emails`, `secrets`, `personal`, `charsBefore`, `charsAfter`, `truncated`; `total()`; `+=`.

## RetentionDisclosure

`provider` (kind name), `leavesComputer`, `summary`, `facts` (list), `sourceUrl`, `checkedOn`.

## PayloadPreview (Qt)

`destination` ("this computer" or host:port), `leavesComputer`, `provider`, `model`, `decision`
(policy allowed/code/reason), `headers` (name, value; credentials `[REDACTED]`), `body`, `report`,
`retention`.

## TranscriptEntry / file

`{"version":1,"session":"<id>","entries":[{"at":"<ISO-8601 UTC>","provider":"..","model":"..","request":"..","response":".."}]}`;
request/response redacted on write.
