# Output contract: RP-173

`docs/lab/eng-support/rp173-data.json`:

```json
{
  "commit": "<40-hex origin/main id>",
  "features": [{"feature": "MG-6NN", "spec": "...", "tests": ["tests/..."],
                "counts": {"FR": {"direct": 0, "indirect": 0, "none": 0}, "SC": {...}}}],
  "requirements": [{"feature": "MG-6NN", "id": "FR-001", "line": 0, "text": "...",
                    "class": "direct|indirect|none", "evidence": "tests/x.cpp:12", "reason": "...", "tier": 1}],
  "totals": {"FR": {...}, "SC": {...}},
  "modules": [{"path": "src/...", "ref": "direct|include|none", "tier": 1, "reason": "..."}],
  "entry_points": [{"kind": "cli|mcp", "name": "...", "defined": "src/...:N", "tested": null, "tier": 3}]
}
```

`docs/lab/eng-support/r5-traceability.md` sections: audited commit and method; totals; per-feature table; none-list per feature; hand verification; untested modules and entry points by tier; top 10; proposed tests; limitations; reproduction.
