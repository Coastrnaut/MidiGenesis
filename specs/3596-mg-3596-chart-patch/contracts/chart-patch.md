# Contract: chart_patch and the repair loop (MG-3596)

## Core (mg_core, `mg::orch::chartpatch`)

- `stagePatch(service, flow, patch, source) -> PatchResult`. It never commits a version. On `staged` exactly one
  candidate is kept. On `refused` nothing is kept.
- `applyPatch(service, flow, candidateId, person) -> Result<CommitResult>`. Only a person may apply. The checks of
  FR-009 (`recheckApply`) run inside `CandidateFlow::apply` for every chart.patch and chart.repair candidate, so the
  kept candidates panel and every other surface apply through them.
- With a placement, the result's `scope` also has `placement`, `iteration`, `pass_begin` and `pass_end`; notes belong
  to the pass by their MG-3595 trace.
- `repairChart(service, flow, transport, options) -> Json` (the RepairRecord). It sends at most 2 requests and never sends the same
  request twice.

## Refusal codes

| Code | When |
|---|---|
| `chart.patch.request` | malformed request (missing field, bad kind, empty fields list, unknown field) |
| `chart.patch.stale_base` | head is not `base_revision` |
| `chart.patch.source_mismatch` | kept source SHA-256 differs |
| `chart.patch.source_stale` | head score is not the rebuild of its kept source |
| `chart.patch.block_missing` / `chart.patch.block_ambiguous` | block not found / found twice |
| `chart.patch.block_changed` | old block SHA-256 differs |
| `chart.patch.block_shape` | new text is not one block of the same kind and name |
| `chart.patch.scope` | bad lanes, ticks, placement or iteration |
| `chart.patch.new_errors` | F1 error keys not in the base (includes a result that does not build) |
| `chart.patch.out_of_scope` | a difference outside the scope or a song-level difference |
| `chart.patch.field_not_permitted` | an in-scope change of a field not listed |
| `chart.patch.no_op` | same block or same score |
| `chart.patch.locked` | `orch::checkLocksBeforeSaving` refuses |
| `chart.patch.not_reproduced` | Apply: re-splicing the recorded blocks on the head does not give the stored result |
| `chart.project.no_source` | not a chart version (MG-3573) |
| `chart.repair.nothing_to_repair` | F1 finds no error |
| `chart.repair.reply` | empty, oversized or not one sent block |
| `chart.repair.no_block` | every error lies outside a PAT or SECTION block; nothing is sent |

## Surfaces

- `studio chart patch --project DIR --patch FILE [--branch B]`: prints the PatchResult. Exits 0 when staged or refused,
  2 on a usage error, 3 when the project cannot be opened.
- `studio chart repair --project DIR --replies FILE [--branch B]`: FILE is `{"replies": [{"status": "ok", "text": ...},
  ...]}` (status ok, uncertain, failed or cancelled), used in order; with none left an attempt counts as `failed`.
  Prints the RepairRecord. Exits as above, and 4 for a malformed patch or replies file. It never contacts a provider.
- MCP `chart.patch` (propose): input `project_id` plus the request fields. Output: the PatchResult. No path, no apply.

## Candidate source and stored parameters

The candidate source is `ai_verb` for MCP `chart.patch` and the repair loop, and `tool` for `studio chart patch`. The
stored parameters hold only:
- `base_revision`, `source_sha256`;
- per replaced block N (from 1; one for a patch, up to two for a repair): `block.N` ("KIND name"), `block.N.old_sha256`,
  `block.N.new_sha256`;
- `scope.lanes` (comma-separated ids), `scope.ticks` ("begin-end") and `fields` (comma-separated).

The tool is `chart.patch` or `chart.repair`. In every result object `candidate` is the kept id, or "" when none is kept
(one JSON type on every surface).

They hold no prompt, no reply text and no credential.

## Repair outcomes

`repaired`, `attempts_used`, `no_progress`, `cancelled`, `uncertain` (not known whether received), `failed` (known not
delivered), `nothing_to_repair` and `refused` (the head cannot be repaired by a block patch: no source, a stale source,
or no error inside a block). Every stop sends nothing more: no resend and no other transport.
