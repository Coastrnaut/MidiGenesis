# Contract: repair loop additions (MG-3597)

- `RepairOptions` adds `maxRequestBytes` (default 400000), `maxReplyBytes` (default 2 x `replyLimit`) and an optional
  `revision {instruction, blocks}`.
- `repairChart` returns `mg.chart.repair/1` with added fields: `run`, `kind`, `budget {max_request_bytes,
  max_reply_bytes, reserved_request_bytes, reserved_reply_bytes, request_bytes, reply_bytes}`, per attempt `reserved`
  and `actual` bytes. New outcomes: `revised`, `budget`, `refused`. New refusals: `chart.repair.open_send`,
  `chart.repair.request`, `chart.repair.rewrite`.
- `closeOpenSend(service, branch, run, person) -> Result<Json>`: records `uncertain_closed` (with `closed_by`) and the
  end; errors `chart.repair.not_open`, `candidate.person_only`. A send is open while it has no outcome or its outcome is
  `uncertain` or `cancelled`. `studio chart repair --close-uncertain` closes as `Actor::cli`.
- `studio chart repair [--replies FILE] [--revise TEXT --block REF ...] [--max-request-bytes N] [--max-reply-bytes N]
  [--close-uncertain RUN] --project DIR [--branch B]`; exits 0, 1, 2, 3, 4, 7 as before.
