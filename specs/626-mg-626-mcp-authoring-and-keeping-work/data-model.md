# Data model: MCP authoring and keeping work

## Session Candidate (extended, in memory)
| field | type | notes |
|---|---|---|
| id | `c_`+32 hex | unchanged |
| projectId | `p_`+32 hex | session project or listed project |
| baseRevision / revision | `r1-`+64 hex | revisionOf(project) |
| project | mgl::Project | plan + score |
| diff | mgl::ScoreDiff | against base (project or parent candidate) |
| parentCandidateId | string | empty for compile results |
| transactionJson | string | empty unless origin = transaction |
| origin (new) | transaction / mgl_compile / evolve_refine | |
| replay (new) | string | compile: seed; refine: compact request JSON |

## Session-only Project (new use of ProjectEntry)
- id `p_`..., rootId `session`, name `session/<title or untitled>`, file empty; opened with an empty project.

## Song Candidate (existing)
- revision id, envelope content hash, draft branch `assistant/mgl-<seq>`, origin branch id; author agent:assistant.

## Approval (existing)
- version with operation `approval`, authorType user, resultHash == candidate hash, on the origin branch, sequence
  greater than the candidate's.

## Export Blob (result only, never stored)
- mgl: canonical text (empty when the version has no attached plan), mgl_sha256; midi: base64, bytes, sha256;
  approved_revision; written_to_disk false.

## State transitions (song candidate)
`staged (draft branch)` -> person approves in studio -> `approved` -> `song.export` returns blob.
`staged` -> export -> refused `mcp.song.not_approved` (state unchanged).
