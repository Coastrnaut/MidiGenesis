# Research items, group O: records of AI calls (attempts, failures, call time, model names, run logs)

Code read: origin/main at f457162322; the files used here had not changed at 4ed0625108. Everything is by reading; no
program or test was run. One line per item is in `rp-loop-o.tsv`.

| Result | Count | Items |
|---|---|---|
| needs engineering | 4 | RP-434, RP-594, RP-597, RP-740 |
| covered by open MG ids | 7 | RP-420, RP-421, RP-527, RP-551, RP-635, RP-715, RP-716 |
| duplicate | 1 | RP-738 (of RP-551; its other half is met by MG-3528) |
| owner | 3 | RP-351, RP-352, RP-353 |

Most covered items need several ids. They close only when all the ids named in the table are done.

## Real gaps

1. **The studio throws its AI call records away** (RP-594). The layer that writes a call record into the song project is
   added only when `persistentAudit` is set (`src/qt/provider_factory.cpp:422`). Only tests set it. The other store,
   `AuditStore::save` (`src/qt/auditstore.cpp:105`), has no caller. The privacy guide says "Every exchange through a
   project adds one row" (`docs/guides/privacy-security.md:150`). An earlier bug report (F5-05 in
   `docs/lab/eng-support/bug-audit/area-5-orchestration.md:120`) asked for both the spend record and the call record.
   MG-833 built the spend record only (`src/gui/mainwindow.cpp:281`).
2. **A call that was never sent counts as a very fast call** (RP-434). `src/ai/consent/audit.cpp:332` and `:366` store a
   time for every record. A refusal for missing consent or a missing key gets a time near 0, which enters the totals
   (`:557-559`). `tests/qt/test_provider_latency.cpp:181` expects this.
3. **The project's call record can show the requested model as the one that answered.**
   `src/workspace/provider_audit.cpp:92` stores the requested name when the reply names none, and it never keeps both
   names. `docs/guides/privacy-security.md:154-156` says the opposite. This shows only after gap 1 is fixed.
4. **Two guides describe a resend that no shipped route makes** (RP-597). They say a rate-limited request is sent again
   automatically (`docs/guides/ai-composer.md:884`, `:892`; `docs/guides/privacy-security.md:33`, `:240`). Every shipped
   route turns this off (`src/qt/provider_factory.cpp:282-289`, `src/qt/studioprefs.cpp:134`,
   `src/gui/provider_studio.cpp:963`). The rule also leaves out a resend that exists: after HTTP 401 or 403 the request
   goes out again with the next key of the key file (`src/ai/keys/keyfile.cpp:376-396`).
5. **LM Studio's tool-server settings are not checked** (RP-740). `src/ai/provider/local_server_log.cpp:25-54` reads one
   setting, the prompt log. The guide warns in general words that LM Studio can open other tools to its callers.

## Engineering tasks without an MG id

**Task 1, gaps 1 and 3 (do them together).** Set `persistentAudit` beside `persistentBudget` in
`MainWindow::applySpendSafety`. Add to the project's record: the requested model, whether the reply named a model, the
call time, and cache read and write counts. This needs a store migration; MG-3867 (pending) needs one too, so plan both.
Test: with a mock provider, one composer request and one Compose request leave two rows, still there after reopening.
A reply without a model name reads "not named by the provider". Planted failures: a build without the binding (0 rows),
and a silent reply stored under the requested name.

**Task 2, gap 2.** Leave the call time empty when `failedBeforeSending` (`src/ai/keys/budget.cpp:345`) is true or the
record's own check refused the request. Also subtract the wait for a person's budget approval, as is done for the key
lookup. Test: refusals for consent, key, model pin and budget have no time and are not in `millis_known_calls`; an
approval that waits 400 ms does not add 400 ms. Planted failure: the present code. The assertion at
`tests/qt/test_provider_latency.cpp:181` must change.

**Task 3 (guide, until Task 1 is built).** Change `privacy-security.md:150` to say that the studio keeps spend
rows for each call but does not yet save the full call record.

**Task 4, gap 4 (guides).** Replace the resend rule in both guides with one table of every automatic repeat: a stored
request whose host name was not found (never sent), and the next key after HTTP 401 or 403 (refused, with a notice). Say
that a rate limit is never resent by the studio. Also remove the text about a local provider answering for a failed one
(`ai-composer.md:938-941`); only tests call that helper. Test: a guide check reads the table and compares it with the
retry limit of each shipped route. Planted failure: one route with a retry limit of 1.

**Task 5, gap 5 (small).** Report LM Studio's tool-server settings as on, off or unknown beside the prompt-log line. The
names of these settings must first be read from a real LM Studio settings file; I did not have one. Test: three fixture
files give on, off and unknown. Planted failure: a missing setting reported as off.

**Two wording additions to open ids.** MG-1329 AC-3: a secret sweep that scanned zero files fails. MG-2103 AC-1: each
benchmark cell also carries its effort setting and its own cost.

## Questions for the owner (each needs new model calls)

- RP-351: does a higher effort level or another provider give more accepted songs on the same briefs?
- RP-352: how much do songs and first-attempt failures vary when the same brief is sent again?
- RP-353: does caching or a shorter history get a musician to a playable result sooner? Do Tasks 1 and 2 first, because
  the time figures would otherwise be lost or wrong.

## Paper

`docs/lab/paper/manuscript.md:259` says that in the later build "call latency is recorded". The record has the field, but the
studio does not save the record. Proposed text: "the call record has a field for call latency, which the studio does
not yet save". No result uses it.

## What I did not check

- No build, test or program run. "No caller" is a text search over `src/`, `include/`, `tools/` and `plugins/`.
- Provider documents on safe resending (RP-352) were not read. No request log or paid-run checkpoint was opened, so I do
  not know whether the old paid lanes kept these rules.
- For MG ids recorded as pass I read the code or test named in the table, not every clause.
- Words searched in the engineering ledger for gaps without an id: latency, not sent, retry wait, approval time;
  persistentAudit, AuditStore, workspace audit, provider audit; served model, requested model, model name;
  automatic resend, rate limit, account failover; LM Studio, mcp.json, MCP settings.
