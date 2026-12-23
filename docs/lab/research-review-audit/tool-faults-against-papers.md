# Do the known tool faults contradict our papers? (group R68, 2026-12-23)

Status: finished. The method was committed at 03:11 EST, before any verdict; reading of the papers had already begun by then. Reading only: no
product program, build, test or provider was run. Proposals only; no paper was edited.

## Question

Groups R51, R52, R60, R62, R63 and R64 found places where the program says less, or something else, than it does. Do sentences in our papers
say the opposite?

## Method (fixed before the results)

- **Papers.** `manuscript.md`, `technical-report.md`, `mgchart-manuscript.md` and `argument-map.md` in `docs/lab/paper`, read from the first line to the last, at
  50a976122a. Line numbers are those of that commit.
- **Which sentences.** Every sentence that says what the program, its tools, limits, safeguards or records do: locks, refusals, budget, consent,
  audit, sandbox, transcripts, tool replies, provenance, "never silent", "always announced", "every". Sentences that report a measured
  number are taken only when they also state such a property.
- **Which build.** The build that the sentence is about: the papers' pin `f30c9b8d`, the frozen build `3190b5597e`, or the later one it names. The
  code of that build is read with `git show`. A fault found on a December 22 build is not carried back without reading the older code.
- **Verdicts.** *Stands*; *stands only for the pin* (true there, not for a later build); *wrong*; *too broad* (true for the tested path, not for all that the
  sentence covers); *cannot be told*.
- **A proposed sentence** for each wrong or too broad one. It replaces text inside the same line, so no line is added or removed.
- **Order.** Abstract and contributions first, then claims about safety and records, then the rest.
- Sentences under "Consequences fixed before the runs" are never changed.
- **Planted statements**, sorted by the same reading of the pin's code: P1 (true) "A commit to the song workspace that is based on an old
  revision is refused." P2 (false) "When the outcome of a paid request is uncertain, its reservation is released."

# Results

## Answer

- **The abstracts and the contribution lists stand.** No known tool fault contradicts them.
- **Two kinds of sentence are wrong**, for the pin and for the RC1 build: what is recorded of a model's answer (W1), and that a request with an uncertain
  outcome is never sent again (W2).
- **Two kinds are too broad:** caps on reserved spend (W3) and per-call records (W4). The parts exist and are tested, but at the pin the studio does not use them.
- **The chart paper's claims stand;** its list of cases without a message can be fuller (W5).
- No measured number was found to change. X1 to X8 called no model, and the second request of W2 is made only by a studio menu: no validation tool in `tests/tools`
  calls that function in either build.

**Planted statements.** P1 came out true: `src/workspace/service.cpp:495` at the pin refuses with `ws.service.stale`. P2 came out false:
`src/workspace/provider_budget.cpp:84-111` charges an uncertain attempt at the full reserved amount, and `:352-368` marks interrupted ones uncertain.

## Evidence

"Pin" is f30c9b8d, "RC1" is 3190b5597e. Paths are the same in both unless said.

- **E1, what the song keeps of an answer.**
  - AI song flow: each plan request with its hash before sending (`src/orchestration/llm_song_plan.cpp:280-301` at the pin), then the result with provider, model, usage, request hashes and
    the hash of the last reply (`:330-342`), and the accepted plan as text (`:396-421`). RC1 also keeps a refused plan (`:711-727`).
  - The brief is stored before anything is sent (`src/gui/brief_panel.cpp:251`), whether or not transcripts are on.
  - Role requests with tools in that flow: every answer is stored with its full text and tool inputs (`src/workspace/durable_tool_loop.cpp:75-93`, `:276`, `:369`; joined to the session at
    `src/gui/composer_session.cpp:269-281`, RC1 `:332-344`). Tools are on by default there (`src/gui/ai_song_flow.cpp:302`, RC1 `:364`).
  - A stored candidate of a role has role, profile, model and a mock mark; no hash, no usage (`src/orchestration/candidate_store.cpp:131-136`).
  - Generate > Compose stores a source label and a note (`src/gui/mainwindow.cpp:1362-1363`, `:1423-1424`).
  - Transcripts: the only caller that writes one is the connection check, with its fixed question (`src/gui/provider_studio.cpp:656-671`, RC1 `:695-710`). The song's own encrypted
    transcripts have no caller that saves (`TranscriptVault::save`).
- **E2, the audit.** The layer that writes an audit row must be asked for. In `src` nothing asks, in either build; the validation tool does (`tests/tools/real_validation.cpp:738`, RC1 `:1348`).
  Otherwise the list of calls lives in memory and ends with the provider object. Main 496b67fb6a: `mainwindow.cpp` does not ask either. In RC1 the command `studio provider request`
  can write a file with request and reply hashes (`src/cli/studio_provider.cpp:267`, `:373`).
- **E3, the second request.** `requestPlan` goes on after *any* failed call and asks again (`src/ai/ai.cpp:266`, RC1 `:272`). Generate > Compose with a local model calls it with two attempts
  (`src/gui/mainwindow.cpp:1412`, RC1 `:1471`). A timeout is such a failure (`src/qt/llm.cpp:143`, RC1 `:392`). The second text is the prompt plus "Your previous reply was rejected". With Claude the same
  menu stops at the first failed call (`src/ai/structured.cpp:366-370`), and so does the AI song flow (`llm_song_plan.cpp:344-347`). Fixed by 0ea7e79807 (MG-2570, 2026-12-22). The idea inventory
  had noted the loop (R-IDEA-22400), without the link to the papers.
- **E4, rate limits.** Every studio path sets these retries to 0 (`src/qt/provider_factory.cpp:185-192`, `src/gui/ai_connection.cpp:272`, `src/gui/provider_studio.cpp:555`).
- **E5, budget at the pin.**
  - AI song flow: limits on requests and tokens only, 50 and 2,000,000 for Claude, none for a local model (`src/gui/ai_connection.cpp:270-273`; `src/ai/model_parameters.cpp:256-259`, `:367-372`;
    `include/midigenesis/ai/model_parameters.h:87-88`).
  - Composer session: no layer limits (`src/gui/mainwindow.cpp:404-440`); its coordinator limits calls and output tokens itself (`include/midigenesis/orchestration/coordinator.h:55-57`).
  - Generate > Compose: no layer limits (`:1341-1346`, `:1405-1408`); with Claude a request limit that is 0, no limit, unless set (`include/midigenesis/qt/providersettings.h:32`).
  - Only the connection check has a money cap (`src/gui/provider_studio.cpp:557-560`). Only the validation tool saves reservations (`real_validation.cpp:737`).
  - RC1: `applySpendSafety` adds the person's limits, prices and a saved record for the AI song flow and the composer session (`src/gui/mainwindow.cpp:222-245`, `:492`), not for Generate > Compose
    (`:1388-1402`, `:1456-1470`).
- **E6, charts.** `silent-cases-count.md` and D3 to D6 of `format-texts-against-reader.md`. `src/mgl/chart_diagnose.cpp` at 1996e5c352 warns in CHART 3 about a control past the pattern or the bar
  and about SOUND and PROGRAM lines; it has no check for a control in a pattern bar that no use plays.

## Proposed sentences

Each text stands once in its line, checked by a script. No line is added or removed. Line manuscript:434 has two changes.

### W1. What is recorded of a model's answer

The papers name two things as the rule: hashes by default, full text only with transcripts. Both are untrue, in both directions. More text is kept than they say (the brief, the plan, role answers from tool use), and the transcripts switch keeps less than they say (one fixed test question and its answer).

- **manuscript.md:658** *wrong (pin and RC1 build)*. Evidence E1.
  - now: "(by default request and reply hashes, usage and the accepted musical result; the full prompt"
  - proposed: "(in the AI song flow the song keeps the brief, request and reply hashes, usage, the accepted plan and, in full, role answers from tool use; the full request"
- **manuscript.md:659** (same sentence). Evidence E1.
  - now: "and reply only when transcripts are switched on)"
  - proposed: "is not kept; other role requests leave a model label at most; transcripts hold only the connection check)"
- **technical-report.md:866** *wrong, same claim*. Evidence E1.
  - now: "By default they are recorded as hashes and the musical"
  - proposed: "In the AI song flow the song keeps the brief, hashes, usage, the plan and, in full, role answers from tool use"
- **technical-report.md:867** (same sentence). Evidence E1.
  - now: "result; prompt and reply text are kept only with opt-in transcripts (manuscript Section 3.4)."
  - proposed: "(the full request is not kept, and transcripts hold only the connection check; manuscript Section 3.4)."
- **technical-report.md:461** *wrong for the shipped programs*. Evidence E1, E2.
  - now: "By default the audit stores hashes, identities, counts and outcomes, not prompt or reply text."
  - proposed: "The audit format holds hashes, identities, counts and outcomes, not prompt or reply text, but no studio path saves it; the song keeps the brief, plan and tool-use answers."
- **technical-report.md:462** (same sentence). Evidence E1.
  - now: "Redacted text is kept only with opt-in transcripts."
  - proposed: "With opt-in transcripts the studio keeps only the redacted text of its connection check."
- **argument-map.md:92** *wrong*. Evidence E1.
  - now: "(opt-in transcripts limit what versioned storage keeps)"
  - proposed: "(the full request is not stored; the brief, the plan and role answers from tool use are)"

### W2. "No automatic resend of an uncertain request"

The layer keeps the rule and so does the AI song flow. One older menu path does not, in the pin and in the RC1 build. Claude is not touched by it: that path stops after the first failed call.

- **manuscript.md:361** *wrong for one path (pin and RC1 build)*. Evidence E3.
  - now: "of an uncertain request by the application (at the pin"
  - proposed: "of an uncertain request by the application (with one exception in both builds: Generate > Compose asks a local model a second time after any failed call, fixed later by MG-2570; at the pin"
- **technical-report.md:449** *wrong*. Evidence E3, E4.
  - now: "is limited to rate-limit refusals and one exception."
  - proposed: "does not follow a rate-limit refusal (the studio sets those retries to 0), but it happens in two other cases."
- **technical-report.md:452** *wrong*. Evidence E3.
  - now: "So a call whose outcome is uncertain is still never resent automatically. The"
  - proposed: "The second case can follow an uncertain outcome: Generate > Compose asks a local model once more after any failed call, a timeout included (`src/ai/ai.cpp:266`; fixed later by MG-2570). The"
- **technical-report.md:618** *too broad*. Evidence E3, E5.
  - now: "Caps, per-role shares and at-most-once dispatch bound the request count"
  - proposed: "Where a limit is set, caps, per-role shares and at-most-once dispatch (not kept by Generate > Compose with a local model) bound the request count"
- **technical-report.md:675** *too broad (later build dde52f17)*. Evidence E3.
  - now: "are resent automatically; an optional pinned"
  - proposed: "are resent automatically by this policy (Generate > Compose with a local model still asked twice until MG-2570); an optional pinned"
- **technical-report.md:683** *wrong for one path*. Evidence E3.
  - now: "The application does not resend an uncertain request;"
  - proposed: "The application does not resend an uncertain request, except in Generate > Compose with a local model;"
- **manuscript.md:434** *too broad: true for the AI song flow only*. Evidence E3.
  - now: "No automatic resend by the application of a request whose outcome is uncertain;"
  - proposed: "In the AI song flow, no automatic resend by the application of a request whose outcome is uncertain;"

### W3. "Caps on reserved spend"

The parts exist and are tested. At the pin no studio path asks the layer for a money cap or a saved reservation. The RC1 build does so for the AI song flow and the composer session, not for Generate > Compose.

- **manuscript.md:363** *too broad: gaps missing*. Evidence E2, E5.
  - now: "gaps at the pin: tool results were not redacted,"
  - proposed: "gaps at the pin: the studio put no money cap on a song request and saved no spend or audit row, tool results were not redacted,"
- **manuscript.md:434** *too broad for the pin*. Evidence E5.
  - now: "caps on reserved spend."
  - proposed: "caps on requests and tokens (for Claude by default; at the pin no money cap in the studio)."
- **manuscript.md:456** *too broad for the pin*. Evidence E5.
  - now: "implemented, tested-repo, observed"
  - proposed: "implemented, tested-repo, observed (in the validation tool; at the pin the studio saves no reservation)"
- **technical-report.md:444** *too broad for the pin*. Evidence E5.
  - now: "These parts are tested in the repository."
  - proposed: "These parts are tested in the repository; at the pin only the validation tool saved reservations, and the studio put no money cap on a song request."
- **technical-report.md:2122** *too broad*. Evidence E5.
  - now: "By construction the layer bounds the request count and declared"
  - proposed: "By construction the layer bounds, where a limit is set (by default for Claude in the AI song flow, not for a local model), the request count and declared"
- **argument-map.md:167** *too broad for the pin*. Evidence E5.
  - now: "The caller reserves budget before a call, and the calls are bounded. By construction this limits"
  - proposed: "The layer can reserve budget before a call and bound the calls (at the pin the studio saves no reservation and sets no money cap). Where a limit is set, this limits by construction"

### W4. "Per-call records"

The records are made for every call, but in memory.

- **technical-report.md:457** *too broad*. Evidence E2.
  - now: "The product's per-call records held token usage,"
  - proposed: "The product's per-call records (in memory only; the validation tool saves them) held token usage,"
- **technical-report.md:666** *too broad*. Evidence E2.
  - now: "audit format 2 records `latency_ms` and `stop_reason_raw`;"
  - proposed: "audit format 2 records `latency_ms` and `stop_reason_raw` (no studio path saves these rows yet);"
- **technical-report.md:2025** *wrong*. Evidence E1, E2.
  - now: "the call records hold it for each request."
  - proposed: "the song also holds it for each plan request and for role answers from tool use, but not for every other role request."

### W5. The chart paper: what has no message

The paper says itself that the rule does not hold everywhere, so its claims stand. Its list of known cases can be fuller.

- **mgchart-manuscript.md:180** *list not complete*. Evidence E6.
  - now: "and a control in a pattern bar that no placement plays is dropped (each shown"
  - proposed: "and a control in a pattern bar that no placement plays is dropped. By reading the code only: `over` and CLEAR leave the old bends and controllers in place, a derived lane copies notes but not bends or controllers, and swing moves notes but not bends (`research-review-audit/format-texts-against-reader.md`, D3 to D6). (The first five were each shown"
- **mgchart-manuscript.md:147** *too broad*. Evidence E6.
  - now: "with warnings for lines that have no effect (CHART 3)"
  - proposed: "with warnings for some lines that have no effect (CHART 3)"

## Sentences that stand

In the order of importance. "Stands" means: read in the code of the build, or, where marked *, by an earlier page only.

| Where | What it says | Verdict and reason |
|---|---|---|
| manuscript:39-40, 76-77, 1540-1541 (abstract, introduction, conclusion) | a revisioned, lock-checked workspace guards edits | stands: stale and lock checks at every commit (`service.cpp:495`, `:508-530` at the pin). That section locks guarded only their own record is said at 380 and 436 |
| manuscript:181 (contributions) | locks are checked for every actor; no experiment shows it against an agent | stands |
| mgchart:26-29, 84-87, 118-119 (abstract, claims, contributions) | the layer is *designed* to report what it cannot play; no claim of no silent loss | stands as a design aim; section 2.2 lists exceptions |
| manuscript:250-251, technical-report:344 | `midigenesis_mcp` works on read-only copies in memory | stands for projects; exports to files need a grant at start (`src/mcp/export_tools.cpp:55`) |
| manuscript:223, 252-254, 289, 313, 435, 1831; technical-report:350, 1945 | an invalid plan gets one repair, then refusal, no silent offline fallback | stands for the AI song flow (the offline plan needs a shown announcement, `src/gui/ai_song_flow.cpp:240-250`). Generate > Compose does fall back to the offline planner; its status line says only "(plan: algorithmic)" (`src/gui/mainwindow.cpp:1205-1209`), the reason goes into the file. The papers do not describe that menu |
| manuscript:361-362 | no silent switch between remote providers | stands (`src/ai/provider.cpp`, `sendWithLocalFallback` refuses a remote one) |
| manuscript:547, technical-report:372 | a failed, refused or cut plan answer ends the attempt; never resent | stands for the flow it describes (`llm_song_plan.cpp:344-356`) |
| manuscript:260 | the studio does not yet save the call record's latency | stands; it saves no part of that record |
| manuscript:368-370, technical-report:479-483 | role tools read, analyse or propose; changes are staged; no shell, network, file or code tools | stands (`src/orchestration/role_tools.cpp`); the number 16 was not counted again |
| manuscript:374-389 | stale refusal, branches, merges, locks bind roles, section locks | stands; the faults of later builds that are known are in the text * |
| manuscript:412-418, technical-report:531-534 | export drops things without a message; files carry no mark | stands * |
| manuscript:1821-1824, technical-report:1935-1938 | RC1 did not report that a role fell back; MG-1141 does | stands * |
| manuscript:1861-1863 | failed writes of the run's logs go unnoticed | stands; it already admits the fault * |
| manuscript:2085-2086, technical-report:2079, argument-map:28, 40, 175 | accepted LLM results are recorded, not reproducible | stands for the musical result |
| manuscript:2313-2315 | offline by default, nothing sent before consent, edits and locks have the last word | stands |
| manuscript:2319 | the project record keeps that a model took part | stands: labels in the plan record, the version history or the composition's data (E1) |
| technical-report:453-455 | a durable retry policy exists; only tests call it | stands only for the pin: in RC1 a lab command calls it (`src/evolution/lab_commands.cpp:628-637`) |
| technical-report:428-429 | no check compares requested and served model | stands only for the pin (dde52f17, table row at 675) * |
| technical-report:2764 | budget caps were seen in logs and are tested | stands: it names the validation tool |
| argument-map:162, 163, 165, 174, 175 | conflict refusal, versions, network limits, provenance | stand |
| argument-map:88, 166 | "spend records", "per-call cost records" | stand as design; at the pin only the validation tool saves them (E2, E5) |
| mgchart:172-174 | what the program warns about | stands for the cases tried (E6); CHART 3 cuts a ramp at the pattern's end without a message, and the sentence says "CHART 1 and 2" |
| mgchart:87, 180-181 | today's checker warns; a trace per note exists, none per control | stands * |

## Cannot be told

- technical-report:485: when a role answer is refused, "the provenance label records it". The label holds the reason (`src/orchestration/role.cpp:260`), but whether the
  studio saves the label in the song was not found. A stored candidate has no such field (E1).
- mgchart:286: the run refused to start with an API key set. That is the run script, which was not read here.

## Not checked

- "Consequences fixed before the runs" (manuscript:1103-1111) was read and is left alone.
- Nothing was run. That a second request leaves the computer rests on reading the code, not on a capture.
- The four papers were read in full. Not read: the supplements, run scripts, evidence records and other files in `docs/lab/paper`.
- Consent, network and redaction code was read only where a sentence turned on it. No sentence about a sandbox was found.
- Whether a merge limited to some tracks or bars drops the rest silently (`false-success-mcp.md`) also in RC1 was not checked; no paper sentence speaks of such a merge.

## Second reading by the research lead (2026-12-23, 03:34 EST)

By reading only. I read the code behind W1, W2 and W3 at the pin, and the callers in the RC1 build: **right.** `requestPlan` goes on after any failed call; Generate > Compose
asks for two attempts; stored role answers hold the full text; only the connection check writes a transcript; the only place at the pin that saves reservations or audit rows is the validation tool.

All 25 corrections are in the papers. Two differ from the proposals: line 180 of the chart paper says that `over`, the derived lane and swing were **shown with charts** (D3, D4, D6), not by reading only; and
manuscript:361 names the two builds. Not read again: the two sentences under "Cannot be told", and the sentences that stand.
