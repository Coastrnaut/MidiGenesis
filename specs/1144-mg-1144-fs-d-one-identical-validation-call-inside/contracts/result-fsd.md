# Contract: `result.json` `fsd` block (study mode only)

```json
"fsd": {
  "issue_text_sha256": "<64 hex>",
  "issue_text_pinned": "<64 hex or null>",
  "check_draft_metric": "yes|no",
  "constants": {
    "shared_check_sentence": "<MG-1133 constant, quoted>",
    "t_only_sentence": "<MG-1133 constant, quoted>",
    "plan_feedback_sentence": "The draft was checked and has these issues: <issue lines>. Fix them and answer again."
  },
  "windows": [
    {"key": "<window key>", "native": false, "drafts": 2, "validation_calls": 2, "issues_total": 1,
     "checks": [
       {"outcome": "quarantined", "issues": ["ingest.range /patch/add/1/pitch: pitch must be 0..127"]},
       {"outcome": "accepted", "issues": []}
     ]}
  ]
}
```

Rules: written only in study mode (variant `plan_feedback`, or `--issue-text-sha256` / `--check-draft-metric` given);
`drafts == validation_calls` == the number of `checks` for every window; a check holds at most 20 issue lines, as the model was sent them before the privacy layer; windows in window order; native windows have 0/0. Without study mode
`result.json` is byte-identical to the pre-feature build (FR-011).

MG-3820 changes the text in use: `issue_text_sha256` then names that text, and the hash of this feature's text stands beside it as
`issue_text_without_positions_sha256` (its contract: specs/3820-mg-3820-fullsong-issue-text-positions).
