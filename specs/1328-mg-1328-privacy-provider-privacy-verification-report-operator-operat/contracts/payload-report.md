# Contract: `studio privacy payload-report` (MG-1328)

Read-only studio command (side effect `read`, base revision `none`); exit codes 0, 1, 2, 3, 4, 7 as the other read rows.

```text
midigenesis_studio_core studio privacy payload-report --input SONG --audit AUDIT.json
    [--shared title] [--shared track_names] [--context-file CONTEXT.json] [--json]
```

Params (request form): `audit` (string 1..4096, required), `shared` (array of "title" | "track_names", unique),
`context_file` (string 1..4096).

Context file: `{"account_email": "...", "user_name": "...", "personal_terms": ["..."]}`; all optional; each string
<= 320 bytes; at most 64 personal terms; other keys refused. The terms become `PrivacyPolicy.personalTerms` of the
inventory (kind personal_term).

Result (`--json`, `result`):

```json
{"schema": "mg.privacy.payload_report/1", "outcome": "minimal|not_minimal|minimal_for_measured",
 "sharing": {"title": false, "track_names": false},
 "counts": {"records": 0, "cloud": 0, "measured": 0, "not_measurable": 0, "mock": 0, "not_cloud": 0, "minimal": 0,
            "surplus_fields": 0},
 "records": [{"seq": 0, "status": "cloud|not_cloud|mock|not_measurable", "minimal": true, "surplus": 0,
              "present": [{"kind": "track_name", "position": 2, "needed": false}]}],
 "not_measured": [{"kind": "track_name", "position": 0, "reason": "short|alias"}]}
```

Never in the output: any personal value, request text, key or path.

Errors (nothing printed from the inputs): `studio.usage.params` (bad `shared` value), `studio.io.audit` (3),
`studio.io.audit_encrypted` (3), `studio.parse.audit` (4) from `readAuditFile`; `privacy.report.context` (2: context
file missing, not JSON, unknown key, value over 320 bytes or invalid UTF-8).

Core API (include/midigenesis/ai/payload_personal_report.h, mg_core):

- `PersonalInventory personalInventory(const Composition&, const PrivacyPolicy& sharing, const OperatorContext&)`
- `RecordMeasurement measureRecord(const AuditRecord&, const PersonalInventory&)`
- `PayloadReport measureAudit(const SessionAudit&, const PersonalInventory&)`
- `Json payloadReportToJson(const PayloadReport&)`

Shared helper (include/midigenesis/core/text_fold.h, mg_core; shared with MG-1298):

- `std::string foldCaseUtf8(std::string_view)` - Unicode simple case folding for U+0000..U+058F; invalid UTF-8 bytes
  are kept unchanged.
- `bool containsWholeWordFolded(std::string_view haystack, std::string_view needle)`
- `bool containsFolded(std::string_view haystack, std::string_view needle)` (substring; used by MG-1298)
