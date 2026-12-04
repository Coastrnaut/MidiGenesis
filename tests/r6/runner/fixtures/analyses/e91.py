def analyze(ctx):
    ctx.exclude("arm B cell 1", "technical failure: crash with recorded exit code (pre-declared exclusion)")
    return {"outcome": "not_estimable",
            "reason": "data gate not met: no recorded responses for arm B (at least one per arm required)",
            "coverage": [{"arm": "A", "recorded": 5, "required": 1}, {"arm": "B", "recorded": 0, "required": 1}]}
