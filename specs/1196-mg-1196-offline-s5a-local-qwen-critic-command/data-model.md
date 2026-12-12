# Data Model

## Fact line
`<id><mark><text>\n`, id `F1`..`Fn` in measurement order, mark ` ! ` when out of band, else three spaces.

## prompt.json
Fields: `system` (S5a text), `user` (`Plan:\n<plan>\nFacts:\n<facts>`), `model`, `endpoint`, `max_output_tokens`
(4096 default), `seed`, `song_sha256`. Written before the request.

## reply.txt
The reply exactly as received (may be empty on failure; then not written).

## hashes.json
`{"prompt.json": sha256, "reply.txt": sha256 or null, "truncated": bool, "parsed": bool, "build": {"version": string, "commit": string}}`. `build` marks the build segment (research ruling §165 2c): a run on an MG-1196 build is never pooled with runs of record.

## reference-3190b5597.tsv
Columns `item sha256`; items `s5a_system` and `facts:<fixture>` per committed dev fixture. Rule: the prompt kit's
values equal these (research ruling §165 2a).
