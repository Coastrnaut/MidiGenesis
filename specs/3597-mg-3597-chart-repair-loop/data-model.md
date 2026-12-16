# Data model (MG-3597)

- **Run event** `mg.chart.repair.event/1` (payload of a workspace event on the branch):
  - `chart.repair.sent`: run, attempt, kind (`repair` | `revision`), base_revision, request_sha256, request_bytes,
    reserved_request_bytes, reserved_reply_bytes.
  - `chart.repair.outcome`: run, attempt, status (`ok` | `uncertain` | `failed` | `cancelled` | `uncertain_closed`, the
    last with `closed_by`; `uncertain` and `cancelled` leave the send open),
    reply_sha256 and reply_bytes (when a reply arrived), progress, codes (sent), candidate (or empty), refusal code.
  - `chart.repair.ended`: run, outcome, attempts, request_bytes, reply_bytes (actual totals).
- **Budget** (in the record): max_request_bytes, max_reply_bytes, reserved and actual per attempt and in total.
- **Revision** (request): instruction (1..4000 chars), blocks (1..4 distinct refs).
