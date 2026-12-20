# Contract: the `asks` part of midigenesis.adherence/1 (MG-1445)

Producers: `midigenesis adherence FILE (--brief BRIEF | --prompt TEXT) [--findings]` and the MCP tool
evaluate.adherence (`adherence` object). Additive: the existing `schema`, `source`, `prompt`, `structure`, `note` and
`findings` are unchanged; `asks` comes after `structure`.

```json
"asks": {
  "items": [
    {"ask": "tempo", "source": "prompt", "requested": "90.000", "status": "met"},
    {"ask": "mood", "source": "prompt", "requested": "dreamy", "status": "unmeasured",
     "reason": "no metric measures this ask"}
  ],
  "met": 1, "not_met": 0, "unmeasured": 1, "total": 2,
  "note": "Every ask of the brief, once. Unmeasured asks are never counted as met."
}
```

Brief JSON field (midigenesis.brief/1): `asks`: array of 1..64 strings (1..200 characters each), free-text asks with no
metric; each is listed as unmeasured. Errors: `adherence.brief.type`, `adherence.brief.value` (CLI exit 4 for a wrong type and 5 for a bad value, as for other
brief field errors).

Unmeasured asks and reasons:
| ask | source | reason |
|---|---|---|
| mood | prompt / plan | no metric measures this ask |
| theme | plan | no metric measures this ask |
| ask | brief | no metric measures this ask |
| role_ranges, chromaticism | brief | checked only by the located findings (--findings), not by the adherence items |
| genre, scale | mgl | declared but not measured by the adherence report |
| tempo, meter (2nd and later) | mgl | declared but not measured: only the first statement is checked |
