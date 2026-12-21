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
       {"outcome": "quarantined", "issues": ["ingest.range /patch/add/1/pitch: pitch must be 0..127 (added note 2: section 0, track Piano, bar 1 beat 1)"]},
       {"outcome": "accepted", "issues": []}
     ]}
  ]
}
```

Rules: written only in study mode (variant `plan_feedback`, or `--issue-text-sha256` / `--check-draft-metric` given);
`drafts == validation_calls` == the number of `checks` for every window; a check holds at most 20 issue lines; windows in window order; native windows have 0/0. Without study mode
`result.json` is byte-identical to the pre-feature build (FR-011).
