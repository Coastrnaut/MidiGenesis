# Data model: FS-D (MG-1144)

## IngestIssue (existing, `result_ingestion.h`)
`code` (ingest.*), `path`, `message` (fixed text, never model text).

## IssueLine (new rendering, FR-003, FR-005)
- Text: `<code> <path>: <message>[ (<place>)]` (place: contracts/issue-text.md); unparsable draft: the single fixed line `ingest.json: the draft is not valid JSON`.
- Order: stable byte-order sort by code, then path, then message; cut to `kIssueLineLimit` = 20.
- Produced only by `formatIngestIssueLines` / `formatUnparsableDraftLine`.

## DraftCheck (new, per validation call)
| Field | Meaning |
|---|---|
| accepted | validator accepted the draft |
| outcome | `ingestOutcomeName` text (`ingest.json` outcome for unparsable text) |
| lines | IssueLine list (≤ 20) |
| issuesTotal | full issue count before the cut |
| codes | issue codes in validator order (repair turn, unchanged) |
Rule: exactly one DraftCheck per draft; created only for a draft that was received.

## FsdWindowCounts (new, per window and run/arm)
`key`, `drafts`, `validationCalls`, `issuesTotal` (sum over drafts), `checks` (one DraftRecord {outcome, lines} per draft,
in order). Invariant: `drafts == validationCalls == checks.size()`.
Windows filled natively have 0/0 and are listed with `native: true`.

## FeedbackTurn (P+ only)
One user turn: `kPlanFeedbackSentence` with `<issue lines>` replaced by the lines joined with `\n`. Sent only after a
rejected draft when fewer than N requests were sent in the attempt.

## P+ attempt states
`request k (1..N)` → draft → check → accepted ⇒ window result; rejected and k < N ⇒ feedback turn, request k+1;
rejected and k = N ⇒ attempt ends, next repair attempt (codes-only repair text) or, after `maxRepairs`, the last
parsed draft goes to quarantine as today. A provider failure or budget refusal ends the window as today
(MG-1079/MG-1134) with no check for the unreceived draft.

## Study mode
On when variant = `plan_feedback` or `--issue-text-sha256` or `--check-draft-metric` is given. Controls only whether
the `fsd` block is written (contracts/result-fsd.md).
