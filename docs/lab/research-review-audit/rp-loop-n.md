# Loop n: what leaves the machine, allowlist, offline proof, no resend

Items: RP-348, 461, 525, 526, 549, 550, 595, 596, 634, 472, 307, 479, 739, 530, 555. Results per item are in
`rp-loop-n.tsv`. Code read: origin/main f457162322. **Everything here is by reading. No build, test, product program or
network request was run.**

Results: 5 met, 2 covered, 6 duplicate, 2 needs-engineering.

## What holds

- **Allowlist.** Relay and tunnel hosts on a fixed list are refused in every mode, look-alike names and private addresses
  are refused, and redirects are never followed. A relay that is not on the list is stopped only if nobody approves it.
- **No resend.** Only a rate limit is resent by itself. A name lookup that failed before anything was sent may also be
  tried again. Server errors, timeouts and dropped connections wait for the person.
- **Offline.** No product network code was found outside `src/qt/llm.cpp`. The Claude Code program makes its own
  connections. The offline probe looks every 5 ms, and the guide says so. A traffic capture is still open.

## Real gaps

1. **The guide promises private tracks that nobody can set.** `docs/guides/privacy-security.md:75-76` and `285-286`, and
   `ai-composer.md:1098-1100`, say that tracks and regions marked private are never sent and that a summary of the rest of
   the song goes only with "wider context". No window, command or workspace code sets either one. The code behind them
   (`src/ai/consent/context_scope.cpp:57`) is reached only from a function that only a test calls. Threat T32 (`:400`) and
   the evidence rows at `:435-436` count it as working protection. MG-488 is recorded pass.
2. **Role tools can read the whole song, and the text shown does not say so.** `SongToolTarget`
   (`include/midigenesis/orchestration/song_tools.h:52-60`) holds no tracks or bars, and
   `src/orchestration/roles/role_tool_session.cpp:31-36` gives it the whole song. A role with `song.notes` (11 role sets in `roles/role_tools.cpp`)
   can read any track, 200 notes per call. The guide says the rest of the song adds "summaries, never notes". The AI
   settings page says only "a musical summary" is sent (`src/ai/consent/privacy_summary.cpp:44-47`). The first consent
   text does mention notes (`src/qt/consent.cpp:20`), so the texts disagree.
3. **The Claude Code route does not say what the provider keeps.** The consent text
   (`src/qt/cli_studio_route.cpp:229-240`) has no word on retention or training. The stored facts
   (`src/ai/consent/privacy.cpp:434-450`) and the guide's provider notice describe the API key route only.
4. **The warning for an open local server is never shown.** `localBindWarnings`
   (`src/ai/provider/connection_status.cpp:453`) and the consent rule that uses it (`src/ai/consent/consent_policy.cpp:29`)
   are called only by a test. MG-660 is recorded pass. MG-1364 AC-3 (pending) covers the work.

## Engineering tasks

**Task 1: make the privacy guide true now (no id found for the text; the control is MG-1306, pending).**
Change: remove the private-track and wider-context sentences from both guides, and mark T32 and the two evidence rows as
library code that is not connected. When MG-1306 is built, the setting must apply to role briefs, song tools and
registry tools, and the sentences can return.
Test: the guide check refuses an evidence row whose function has no caller in `src/`. For MG-1306: mark one track private,
let a mock role ask for it with each tool, and find none of its notes or its name in any captured request.
Planted failure: today's `song.notes`, which returns the notes.

**Task 2: bind role tools to the task's tracks and bars (no id found).**
Change: carry the task's scope (`TaskScope`, already read in `role_context.cpp:50`) into `SongToolTarget`; refuse a request
outside it with a named code. If a run covers the whole song, the settings page, the consent text and the guide must all
say: "role tools can read the notes of any track". Nearest id: MG-1364 AC-2 (pending: fields per role match the declared
policy). MG-1227 (pending, code present) is a different control: it withholds all notes. I found no switch for it in the
studio window, only in the command line and MCP.
Test: a mock role with scope bars 1 to 4 of one track asks for another track and for bar 5. Both are refused, and a marked
passage outside the scope is in no captured request (this is the RP-634 capture). A request inside the scope still works.
Planted failure: the unscoped target.

**Task 3: say what the provider keeps on the Claude Code route (no id names this route; MG-2539 AC-1 is near).**
Change: add a retention statement of its own for the subscription route to the consent text, the settings page and the
guide, with source link and date read. Read the provider's current page first: I did not check which terms apply. Until
it is checked, the text should say "not checked", not the API terms. Also name programs that read a song through MCP.
Test: the consent text of each route carries that route's own source. Planted failure: the API statement on this route.

**Small, under existing ids.** MG-1364 AC-3: the test must go through the connect path, or the same uncalled function
passes again. MG-1365 AC-1: an approved local-network address over plain http also keeps the computer's proxy setting
(`src/qt/llm.cpp:346-348`); whether Qt then uses a proxy was not run. MG-2354 AC-2 says server errors may be resent; the
code no longer does this, so the wording looks out of date.

## Run protocols

None. The one useful capture (RP-634) should wait for tasks 1 and 2; until then it would only repeat what the code shows.

## Owner questions

- Do role answers get worse when the model sees statistics instead of notes? This needs new model calls.
- Should an uncertain request ever be sent again with a key that prevents double work? Today it never is.

## Papers

No false statement found in the lines read. `manuscript.md:357-365` and `technical-report.md:427-452` say that there is no traffic
capture, that no privacy guarantee is claimed and that nothing checks the server binding. The last point is still true of
the product: the check exists but nothing calls it.

## Searches and limits

- Ledger words used for "no id found": private track, withheld track, content scope, statistics-only, unpublished, payload,
  egress, song.notes, tool scope, whole song, retention, training, subscription, Claude Code.
- Not checked: any test result (names and code only), the LM Studio default on Windows, provider terms on the web, the
  frozen build, request logs and checkpoints (closed by the brief), and the full papers (a word search only).
