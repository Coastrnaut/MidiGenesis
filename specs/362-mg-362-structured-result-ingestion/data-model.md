# Data model: MG-362 Structured result ingestion

## Role result (`mg.role.result/1`, wire format)

| Field | Type | Rules |
|---|---|---|
| schema | string | const `mg.role.result/1` |
| summary | string | 0..2000 bytes |
| findings | array (0..64) | `{track?: string <=64, bar: int >=1, message: string 1..500}` |
| patch.add | array | `{track: string 1..64, pitch: 0..127, start: >=0, duration: >=1, velocity: 1..127}` |
| patch.remove | array of int | existing note ids (>=1) |
| patch.modify | array | `{id: int >=1, pitch?, start?, duration?, velocity?}`, at least one field |

Total operations (add + remove + modify) <= 512. No other properties anywhere (closed objects).

## NotePatch (in memory, canonical JSON)

`{"add":[{"duration","pitch","start","track","velocity"}...],"modify":[{"duration"?,"id","pitch"?,"start"?,"velocity"?}...],"remove":[ids]}`,
adds in input order, modify sorted by id, remove ascending. Result hash = SHA-256 hex of the compact dump.

## IngestScope

role; whole song or 1-based inclusive bars [fromBar, toBar]; scope tracks (empty = all tracks).
Whole-song limit: song length + 16 bars.

## IngestIssue

`code` (e.g. `ingest.range`), `path` (JSON pointer or `tool:<id>` / `proposal:<rev>`), `message` (fixed text, never model text). At most 64 issues are kept; a final `ingest.truncated` issue marks more.

Codes: `ingest.provider`, `ingest.isolation`, `ingest.parse`, `ingest.schema`, `ingest.oversized`, `ingest.range`,
`ingest.track`, `ingest.note`, `ingest.duplicate`, `ingest.scope`, `ingest.lock`, `ingest.finding`,
`ingest.tool_call`, `ingest.tool_result`, `ingest.proposal`, `ingest.main_changed`, `ingest.truncated`.

## IngestResult

outcome (accepted | summarized | quarantined); issues; summary (cleaned, accepted/summarized only); findings;
patch; candidate (accepted only); footprint (coordinator `Footprint`); resultHash.

## ToolRunVerdict

outcome; issues; callsChecked; resultsChecked; staged (verified candidates, empty when quarantined);
withheld (candidates of a quarantined run or failing ones); per staged candidate its derived patch and hash.

## task.result event (payload JSON, <= 16 KiB)

`{"schema":"mg.task.result/1","outcome","issues":[{"code","path"}],"issueCount","resultHash","footprint":[...],"staged":[rev ids],"withheld":[rev ids],"calls","results"}` — never summary, findings text or tool content.
