# Data model: MG-3689

## record.json: mg.factory.song/2

Everything mg.factory.song/1 requires (MG-3659 data-model.md), with these changes:

| Field | Rule |
|-------|------|
| schema | `mg.factory.song/2` |
| purpose | study, pilot, smoke, dev or conformance |
| arm.route | cli, api or none; none refuses a `cli` or `api` block; study refuses none |
| build.binary_sha256 | sha256 of the binary that wrote or will send the song |
| build.gated | true or false; true needs `build.gate_ref` (non-empty text) |
| protocol_sha256 | sha256 or null (study check refuses null) |
| order | optional {seed (whole number), position (from 1), order_sha256 (sha256)} (MG-3690) |

## events.jsonl additions (version 2 only)

| Kind | Data added |
|------|-----------|
| result (ok) | served_model (text, optional), served_by (text, with served_model), requested_model (text, optional), attempt_record_sha256 (sha256, optional), order (as header order, optional) |
| step chart, join, repair, hand_edit, rebuild written by the post-step | trace {state none\|pending\|recorded, sha256 (recorded only)} |
| step name trace | output_sha256 is the trace digest; resolves the latest chart event before it |

## Check results

RecordCheck gains `flags` [{code, detail}] for hand_edit and override events in non-study version 2 records.
Study refusals (version 2): factory.record_no_served_model, factory.record_no_protocol, factory.record_trace_pending,
factory.record_study_edit; always: factory.record_route_none (a send in a route none record).

## Trace state machine

(no chart event) → chart event with none | pending | recorded → (step trace) → recorded → (new chart event) → new state.
