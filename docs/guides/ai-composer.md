# AI composer guide

For your first song, follow the AI-first steps of the [quickstart](quickstart.md); this guide explains the same path
in more depth.

MidiGenesis composes fully offline with its own native algorithms. You can also let composer roles ask a model: a
local model server on this computer (for example LM Studio with a Qwen model) or Claude over the internet. This guide
explains what changes when you do: who receives what, when you are asked, what it costs, what agents may do in each
mode, and what is saved if the work is interrupted.

The studio offers AI generation first and falls back to offline. AI is offered as the recommended way to compose, with
offline right next to it. Nothing is contacted until you accept, consent for a cloud provider is recorded first, and
the offline fallback is always announced with its reason. There is no automatic switch from one provider to another,
and a request whose outcome is uncertain is never resent by itself. The status bar counts such requests of the open song
folder, and a role's model change is named before its send.

**Offline.** When you choose Offline in the Models panel, the studio sends nothing, and work that is already running in it is
stopped (a request that had already been sent is shown as possibly charged and is never resent). AI settings then
doesn't look for a model on this computer either, and says so. Only Connect AI and Compose with AI can still look for one, and
they ask you first.

**Local only.** When you choose Local only in the Models panel, only a model on this computer, or on a local server you approved,
is used. Claude Code runs on this computer but sends your request to Anthropic, so Local only refuses it like every other
remote provider, and stops it when it is running (a request it had already been given is shown as possibly charged and is
never resent). Choose Approved remote to use Claude Code. If you never chose a network mode, the list
shows "Not chosen yet": Claude Code works until you choose one, and the other AI providers are not contacted.
If you chose one and it can no longer be read from the settings, the studio stays offline until you choose it again.
The message that refuses Claude Code has a button, **Open the network mode setting**; it takes you there and changes nothing itself.
Using a model on this computer while the mode is Offline or was never chosen sets the mode to Local only, and the question says so
before you accept. If you have turned on Claude Code, the studio asks which one you want: the model on this computer only (a Claude
Code song that is running then ends and may be charged), or that model and Claude Code (Approved remote).

**Offline** and **Local only** in the studio do not stop a song batch that was started from the command line; it goes on
sending to Anthropic. To stop it, run `factory stop` with its run folder. See
[the command line page](../cli/README.md#song-factory-briefs-mg-3653).

**Start screen.** With no song open, the studio offers **Compose with AI (recommended)**, **Compose offline** and
**Open recent** (up to 8 songs), with the connection state in words. Compose offline is one key away (Alt+O).
Choosing offline is announced and remembered (`ai/onlineOffer/choice`); **Don't show this again** skips the screen on
later starts, and File > Start screen... brings it back. Escape closes it without choosing. Every choice works with
the keyboard alone.

## Connect a provider

- **Claude in one step.** Open **File > Connect AI...**, paste your Claude API key and press **Connect**. Pressing
  Connect is your consent to send the key to the official Claude API (`api.anthropic.com`) to check it. A malformed
  key sends nothing. MidiGenesis lists the models the key can use, picks the newest Opus model (or the model you
  pinned in AI settings), stores the key in Windows Credential Manager, records your consent and shows
  "Connected: <model>". If storing fails, everything is rolled back. Errors never repeat the key.
- **A local model (LM Studio).** Start the LM Studio server with a chat model loaded. **File > Connect AI...** and
  the start screen first ask whether to look for a local model; nothing is contacted until you choose **Allow**. After that,
  or when you open **AI settings**, MidiGenesis looks for LM Studio on this computer only (`127.0.0.1`, port
  1234 or your configured local port) and offers "Use local model <name>" with its context length and derived limits.
  In Offline, AI settings says instead: "The network mode is Offline, so nothing was
  contacted. To look for a local model, choose another mode in Models > Network mode, then press Detect."
  Detection sends nothing to the model, and nothing changes until you confirm. A server on this computer needs no
  consent and no key.
- **Parameters.** Context window, output limit, timeout and similar values are derived for you from what the provider
  reports. **Advanced parameters** in the connect dialog shows each value with its source; you can change it and
  **Reset to automatic**. A context window or output maximum that neither the provider nor you stated is marked
  **assumed** with the working value's source. The **Retirement** row shows the date the provider's model list gives
  for retiring the model (or that it states none); after a refresh that moved the date it says "changed from" the
  earlier one. No song or revision changes because of it.
- **AI settings** (next to the connection status) shows whether a key is stored (never the key), lets you replace,
  test or remove it, set up or remove the local model, and lists what is sent and to whom.
- **Budgets.** The **Create** page, the composer session and *Generate > Compose...* limit requests by count, tokens and cost.
  Enter your own prices; see [Cost](#cost).

The status bar always shows the connection in words (for example **AI: offline** or **AI: connected, <provider>,
<model>**). When a provider fails, the studio says why, continues offline and offers **Retry**, which checks the same
provider once and never resends the failed request. More detail:
[provider operations](#reference-provider-operations-budgets-resilience-local-servers-privacy-and-audit).

## Local or cloud

| | Offline | Local server on this computer | Claude (Anthropic API) | Approved server on another computer |
|---|---|---|---|---|
| **Where requests go** | Nowhere. | A loopback address, for example `http://127.0.0.1:1234`. | `https://api.anthropic.com`. | The HTTPS host you added to the allowlist. |
| **Asked first** | Never needed. | Not by default; tick **Ask before contacting model servers on this computer** in the Models panel (*AI providers > Setup*) to be asked. | Always, for that destination and model. | Always, for that destination and model. |
| **Money** | None. | None, but requests and tokens count against your limits. | Billed by Anthropic to your account; cost estimated from prices you enter, shown as unknown without a price. | Whatever that server's operator charges. |
| **Kept by the receiver** | Nothing is sent. | Whatever the server's settings keep; it could forward requests, which MidiGenesis cannot see. | What Anthropic states in its terms. | Unknown to MidiGenesis. |

All providers go through one pipeline (validation, audit, privacy redaction, budget, consent, guarded transport). Model
answers are not reproducible: the same request can give a different answer, for Claude and local models alike.

## Two composer surfaces

- **Composer session panel** (the classic dock, below). It works without a workspace project; then it runs in memory
  and staged changes live in the running studio until you approve them. In a song workspace, with an AI model, each
  answer's proposals are stored in the song as they arrive, so a failure or a crash later in the run does not lose
  them. (A run that can be resumed keeps its own records instead.) If one answer cannot be stored, it is still listed,
  and every later save of the song (also **Edit > Retry save**) tries to store it again. Closing the studio before
  that asks first: **Go back** keeps the window and the answer, **Discard the answer** closes without it. In a song
  without a song folder the same question comes, also during a run. While a paid request is running, the studio asks
  whether to stop it; the answer of a stopped request isn't kept. In a song folder a new session doesn't start while
  such an answer waits; approve or reject it. Each approval becomes one version of the song.
- **Song session of a workspace project.** Modes, saving and interrupted work below apply here. The plan, tasks,
  requests, answers, candidates and decisions are stored in the project before you see them and survive a crash.

## Composer session panel

Start from a brief (genre, a duration of 10 to 1200 seconds and a seed: the lead composer's plan is staged first for
you to approve or reject, then the other roles run) or from the plan in the MGL plan panel. The panel lists the plan,
the proposed changes with their roles, footprints and status, role findings, budget usage and a redacted run log.

- **Approve**: select a staged row and press Approve. The change replaces the studio composition as one undo step;
  other staged changes are re-staged on the new score, or withdrawn when they overlap.
- **Reject**: removes the change; nothing is applied.
- **Cancel**: stops the session before the next role, even while the plan awaits your decision. Staged changes stay
  pending until you decide them.

"Use the selected provider" is off unless you tick it; the session then runs on the native algorithms. With it ticked,
the page names the AI that is asked, and
an approved local endpoint is used directly and Claude only after you allow it in the consent dialog; if you do not,
nothing is sent. Provider calls are limited by the session call budget. More detail:
[composer session panel](quickstart.md#composer-session-panel-mg-221).

## Modes

You choose a mode for each song session. The run policy panel shows exactly what agents may do before you apply it.

- **Guided.** Every plan and every proposed change needs your approval. Only an approved change modifies the song, as
  your own commit against the version the candidate was prepared on.
- **Collaborative.** The session works on a draft branch, never on main. You approve the plan and a list of
  milestones; inside an open milestone, valid results are placed on the draft automatically (locks checked again).
  Main changes only when you merge, after every milestone is approved.
- **Autonomous.** Nothing happens before your explicit start, which records the limits (requests, elapsed time, cost)
  and whether valid results go on the draft or are held for you. Limits are checked before every request. Results go
  to the draft branch only; main changes only when you promote the draft.

In every mode locks apply, agents never write main, and nothing is sent without consent where consent is required.
Run policy changes apply to future tasks only. The session controls are **Start**, **Pause**, **Resume**, **Cancel
run** and **Save & close**, each reachable by keyboard. Pause and Save & close
keep what you typed (the brief, the provider and the plan text), also when the program stops afterwards. Reopening never
starts or resumes anything by itself.

## Routing roles to providers

Each of the 20 composer roles can run offline or use a provider profile (a saved provider, server and model with an
opaque id; it never contains a key, e-mail address or path).

- **Precedence:** a per-task choice wins over a per-role choice, which wins over the default.
- **Offline-only roles:** the revision specialist, the reviewer and the coordinator never consult a model.
- **Not used by an AI song:** the harmony, percussion, counterpoint and expression specialists do not work on a song made with
  **Compose with AI**. The chords, the drum part, second voices and the loudness and length of the notes come from the plan. The
  music theorist may propose other chords and the rhythm specialist other rhythms. The last message of the song says so.
- **No substitution:** if the chosen profile is missing or unavailable, the task fails with the reason. Nothing is
  sent and no other provider, remote or offline, is used instead.
- **Recorded:** every dispatch records the profile, the requested model and the model the provider reported.

**Musical tools.** With Claude or a local model that supports tool use, a role can be offered a small curated set of
musical tools (at most 16 per role, never more than 20 strict tools in a request). Tools only read the song, analyze
it or propose a change; a proposal is stored as a candidate for your approval and never changes the song by itself.
There are no shell, file, network or code tools. A role works through a short tool loop (at most 4 provider calls)
when "Let the AI use musical tools" is ticked (the default), which costs about twice as much. Switch it off for the
session, or per role in the Roles panel. Changes that touch a locked track, chord or note are refused.

## Consent

- **When you are asked:** before the first request to Claude or any server on another computer, and to a local server
  if you ticked **Ask before contacting model servers on this computer**.
- **What you allow:** one destination and one model, for this session or persistently. The dialog defaults to deny.
- **Revoking** cancels this window's request in flight and its queued ones. A request already on its way in another MidiGenesis
  program is not stopped. Granting again does not restart refused work, but your next request works at once. **Revoke all**
  covers every kind of consent (see [Withdrawing a consent](privacy-security.md#withdrawing-a-consent)).
- **Never on your behalf:** reopening a project, resuming a task, switching provider or choosing "retry" never grants
  consent.
- **Seeing the text:** the tab **AI verbs** shows it before you press **Send**. With the Claude API, the text can still change
  after that: file paths, addresses and keys are replaced. A text that is too long is refused, never cut. **Show the payload before sending** in the
  provider studio covers only **Check status** and the test batch of the same window. What each action sends is in
  [the privacy guide](privacy-security.md#what-is-sent-and-what-is-not).

## Cost

- **Prices are yours.** MidiGenesis ships no prices. Without a price, cost is shown as unknown. A request to a
  billable model with no price is refused before sending unless you tick "Send to a billable model without a price"
  in Provider studio (Cost and budget). A local LM Studio server is not billable.
- **Checked on an estimate.** Limits are checked against a preflight estimate (about one token per two characters of
  input, plus the full output limit). The provider can count more input tokens, so a limit can be passed slightly.
- **Reserve before sending.** In a workspace project the **Create** page and the composer session first reserve the
  estimate of every attempt in one save. If a limit could be crossed, or the reservation cannot be saved, nothing is
  sent. After the answer, the reported usage replaces the reservation.
- **All pages share one limit.** Everything the window sends counts together, on whichever page: a limit of 50 requests
  is 50 for all of them. When it is reached, nothing more is sent, and the message names the limit, what is used and where to change it.
  *Generate > Compose...* then makes the song offline (more under "Where the limits hold" below).
  With an open song workspace, each request is entered in the song's cost record before it is sent.
- **The tab AI verbs counts for ever.** With the Claude API its limit is **Max cost** in the provider studio. There it is not a
  limit for one session: everything this tab ever sent counts, and with 0 it sends nothing
  ([details](privacy-security.md#the-tab-ai-verbs-with-the-claude-api)).
- **Cost and token view** lists every attempt, except those of Claude Code and of the
  test batch, and the remaining caps per session, role and provider. Each time you open the
  studio a new period begins; the earlier ones stay in the song.
- **Estimates only.** Your provider's own console is the authoritative bill.

## What is saved and when

In a song session of a workspace project:

- **Before a request is sent**, the request intent, its budget reservation and a journal entry are saved in one save.
  If saving fails, new requests pause.
- **A valid answer** is stored as a candidate with its proposal and usage before it appears. A failed answer stores
  only the failure code and usage.
- **A refused answer** of Vary, Regenerate or Revise with AI, or of a revision request, is kept: its notes and the
  reason in words (part, bar, beat, note and the range of the instrument in your song's tuning). You find it in
  **AI activity** under **Refused AI answers**. It is no candidate, so it cannot be approved. Nothing is sent again.
- **While Regenerate, Vary or Revise with AI asks the model**, its window shows which alternative is being made and the time.
  You can go on working in the studio. **Cancel request** ends the request and sends no further one; alternatives that have
  arrived stay in Approvals, and the cancelled request may be charged all the same. One such action asks at a time. If you
  close its window or the studio meanwhile, you are asked whether to stop the paid request; after **Stop the request and
  close** the window closes when the request has ended. It stays open when an answer arrived that could not be stored.
- **An action that stops early** keeps the answers it already has: they wait in Approvals, and the window says how many
  of how many were stored and why the rest stopped.
- **Several alternatives, and the song can't be saved any more.** The answers stored before are listed in Approvals at once. The
  window says how many of how many are stored, why the rest stopped, and that the last answer arrived but could not be stored.
  If the song is still locked, it says that they are not listed yet, and **Open approvals** tries again. Nothing is sent again.
- **An answer that can't be stored** stays in the action's window with its text. The window says how many requests were sent and that they may be charged. **Store the answer** tries again and sends nothing;
  you can also copy the text or save a copy to a file. Of a reply that was cut off, the song stores only the reason, so copy its text first. Until the answer is stored or discarded the window sends no new request.
  Closing the window or the studio tries once more to store it. If that fails, you are asked; **Discard the answer** loses it.
  A copy in a file is not the song, so closing still asks. When Windows ends its session, the studio only tries once and asks nothing.
- **In a song that an AI wrote** (a chart song), the roles of a plan, a composer session, Regenerate, Vary and Revise work as in
  any song. Each answer waits as a proposal on a draft line of its own, and the AI's notes stay as they are until you approve.
  **Apply** in the MGL plan panel replaces the notes at once, because you pressed it; Undo brings them back. Commands and
  assistants can't do that: they are refused, and nothing is stored.
- **Your decisions** (approve, reject, revise) are recorded. An approval is your commit against the candidate's base
  version, refused if the song changed meanwhile or a lock is touched. A rejected change is kept: in **Candidate decisions**
  you can restore it, wherever you rejected it, once its version was stored. Restoring opens it for a decision again and
  changes neither the song nor its notes; nothing is sent.
- **A checkpoint** is saved every 10 seconds while there are unsaved changes (adjustable 2 to 60 seconds).
- **Save & close** pauses new work, records the open tasks and closes the studio.

Without transcripts, the full text of the prompts and answers of the Claude API and of a local server is not stored in the
project. Encrypted transcripts (Tools > Transcripts) are off by default. When you switch them on for a song, one encrypted copy of each request and answer is kept in that song. Some text is kept without them: in the song the words of your
briefs and of **AI Regenerate**, **AI Vary** and **AI Revise**, and the text of refused and unfinished plans, and in your application data folder every answer of Claude Code and of the Claude API in the tab **AI verbs**. The
[privacy guide](privacy-security.md#text-that-is-kept-without-transcripts) lists where it is and how to remove it.
Deleting transcripts never deletes musical work, versions, candidates or the audit record.

**The answer in the AI panel** (a new song from one sentence, a change of selected bars or of the whole song, a question):

- **Remarks don't refuse an answer.** If the AI's song has a remark but no error, for example a drum row that stops in the
  middle of a bar, you can apply it. The remark is shown before Apply and says how many steps were taken as rests. An
  error, a missing end of the song, or a change outside your selection still refuses it.
- **A refused answer stays readable.** The panel shows the reasons and the whole answer. **Save the answer as a file...**
  writes it to a file you choose. Nothing is sent again.
  Above that button the panel says whether it found e-mail addresses, file paths or keys in the answer. The file holds
  them too.
- **Claude API:** the answer is stored in a file on this computer before it is shown, and the panel names that file. Only
  when that file can't be written is the answer only in this window; then **Cancel result**, the next **Send**, closing the
  window and closing the studio ask first.
  When you open that song again, a notice names, once, each request whose answer could not be stored and has no record that it
  was kept, with its time, model and cost. It says where to look first: the answer may be in the song all the same.
  For a new song that had no folder yet, the studio names such a request at its next start or when you next make a New song with AI window, whichever comes first, and says where to look. Nothing is sent again.
  If transcripts are on for the open song, one encrypted copy is kept as well. The studio can't show its text, so it
  still asks about an answer that is only in this window. This is also true for the **New song with AI** window while another song is open: the copy is kept in that
  open song. A line above **Send** says so in every case and names the song.
- If the song can't store an answer of a composer session or a plan of Compose with AI, that tab shows the answer, or
  lists the changes made from it. The studio writes a shown answer to no file; only a transcript, if you switched
  transcripts on, may hold a copy with private data removed. Otherwise it is only in the window until you save it. The
  next request to a model in that tab and closing the studio ask first. If the program crashes or the power fails, the
  answer is lost, also when you paid for it.
- An answer of a role that couldn't be used is shown in the Session tab, with the role's name. The studio itself writes
  it to no file; but the song's record of the run can hold it, and a transcript, if you switched
  transcripts on, a copy with private data removed. The next session or resume with a model and closing the studio ask
  before it goes.
- **Claude Code:** the answer is stored in a file on this computer, and the panel names that file.
- An answer that was not used can be hidden, copied, and deleted together with its file.
- **An earlier answer comes back (Claude API).** When you open the song again, the AI panel offers an answer you didn't use,
  one that still fits first. The studio checks it against the song first. If it still fits, you can review it and press **Apply**,
  as if it had just come. If the song changed, the panel says so and you can only show, copy, save or delete it. An answer that is
  already in the song isn't offered. Nothing is sent again. An answer to a question is shown this once.
- **Put an answer aside.** **Cancel result**, or **Put aside** in the answer area, puts a stored answer aside without asking:
  it isn't offered again, and the panel says which file still holds it. A new **Send**, closing the window or closing the
  studio doesn't put it aside; it is offered again next time.
- **A new song you didn't save.** When the Claude API is the chosen AI, the next **New song with AI** window offers its answer, says how
  many there are and names their folder. Once you store the song, that song's AI panel offers its other unused answers instead.
- **Closing while a request runs:** the program asks. If you stop the request, it may still be charged; the window closes
  when it has stopped. Or keep the window open, and the request goes on.
- **While a request runs** the list of kinds is off, and **Create** on the first page waits: the AI works on one request at
  a time. If you change the cost cap, a price, the model or the connection, the running request finishes under the old
  settings; the new ones count from the next request. Offline, Local only, a removed host and a withdrawn consent stop it at
  once; for the first two and a removed host the panel names the setting that stopped it.
- **When the song changes after the preview** (an edit, a lock), **Send** sends nothing and asks for a new preview; nothing is
  booked. After an **Apply** that was refused, **Send** stays off until you prepare again.
- **An answer that breaks off** on the way: the part that came is shown with the reason, marked as not complete. With streaming on
  it is the text that came; with streaming off (the default) it is the service's reply as far as it came, also when it stalls, is
  cancelled or can't be read. An answer over the size limit is shown as far as it was read, and the message says that the rest
  wasn't read. You can save it, but not apply it. It is written nowhere unless transcripts are on.
- **A song from a brief** (sentence, brief, **Write**): the studio puts the AI's song on a draft line of the open song
  before it checks it. The panel names that line. The line stays when you press **Discard** and when the song can't be
  applied, and a portable archive of the song holds it too. The main line changes only when you press **Apply**. If you
  change the brief or press **Write** again first, that song can't be applied any more; its answer then counts as unsaved.
- **The window for a new song** stores the song in its folder on every **Apply**. It stays open while another paid answer in
  it isn't saved.

## Interrupted work

When you reopen a project with unfinished provider work, nothing is sent. The Session tab says what the interrupted run
had sent before: how many requests were answered (the Claude API charges them; another server may), and how many have no saved answer and may have been sent and charged. It says
"nothing was sent" only when the song's own records show it. The resume overview lists:

- **Requests of the tab AI verbs whose record wasn't closed** (Claude API): shown once each time the song opens, with
  time, model, key label and amount, grouped by what the song's spending record knows about them. The studio does not send
  them again; see [details](privacy-security.md#the-tab-ai-verbs-with-the-claude-api).
- **Claude Code calls without a known end**: calls that were started and whose end was never recorded, for example because the
  studio was stopped while Claude Code worked. Each is named once, with time, call number, model and kind. The studio does not
  start them again.
- **Requests with an unknown outcome** (sent, but no answer saved). The provider may already have billed them. You can
  retry only after confirming the possible duplicate charge, or abandon them. Agents cannot decide this for you.
- **Interrupted tool loops**, which resume from their last saved step; a propose tool is never run twice.
- **Provider pauses.** This list stays empty for now. After a rate limit, a spend limit or an overload the request fails
  with its reason. The studio repeats nothing by itself: you start the work again or continue offline.
- **Continue offline**, an offer to finish unfinished tasks with the native algorithms.
- **Provider handoff**, which moves a role's unfinished tasks to another provider or offline after a preview;
  consent and budget are checked again, and nothing is sent by the handoff itself.
- **Exhausted budget**: renewing opens a new period with limits you set; earlier spending stays visible.

## Songs and albums in brief

A full song follows a few stages: write a brief (genre, mood, tempo, key, form, length, hook idea), let a model write
a plan in MGL with the hook, lint and validate it, compile it with the engines, measure it, critique and revise at
most three times, choose by your own blind listening, and export.

- The models plan; the engines and the compiler write the notes; the tools measure.
- Metrics are guards, not quality scores. Only your own blind listening judges the music.
- Every AI or MCP change arrives as a candidate you approve; locked material is never changed, and locked bars keep their tempo, metre, key and controller values. Where two sections share a name, tools and roles name one as "Chorus, bar 13".

An album lives in one song workspace: an album bible (motifs, harmonic signature, palette, tempo band, keys) and an
ordered track list, each track on its own branch. `midigenesis_ws album` commands set the bible, add tracks, sequence
them by an energy arc, check and measure the album and export it. Claude Code can run the offline stages over MCP.

The full walkthrough, with every command, is in
[making a full song and an album](#reference-making-a-full-song-and-an-album-mg-640).

## Limitations

- Cost figures are local estimates from your prices; MidiGenesis cannot see your provider's bill.
- What a provider or a local server keeps is outside MidiGenesis's control; see
  [privacy and security](privacy-security.md).
- Mock providers used in tests are labelled "protocol test, not a real model" and never count as model results.

## Reference: AI composer guide (MG-575)

**Start here (MG-604).** For your first song, follow the AI-first steps of the
[quickstart](quickstart.md#the-ai-first-path) (open, Compose with AI, accept, connect, brief, plan, generate, approve,
edit, review, export); this guide explains the same path in depth and does not repeat those steps.

MidiGenesis composes fully offline with its own native algorithms. You can also let some composer roles ask a model:
a local model server on this computer (for example LM Studio with a Qwen model) or Claude over the internet. This
guide explains what changes when you do that: who receives what, when you are asked, what it costs, what agents may
do in each mode, and exactly what is saved if the work is interrupted.

Since the owner amendment of 2026-12-01 (MG-585) the studio offers AI generation first and falls back to offline. You
are offered AI as the recommended way to compose and offline right next to it; nothing is contacted until you accept,
consent for a cloud provider is still recorded first, and the offline fallback is always announced with its reason. There
is no automatic switch from one provider to another, and a request whose outcome is uncertain is never resent by itself.

**Start screen (MG-586).** When the studio starts with no song open, a start screen offers **Compose with AI
(recommended)**, **Compose offline** and **Open recent** (up to 8 songs), with the connection state in words. Compose with
AI starts the AI connection flow; until a connection flow is installed it says that no AI provider is set up and keeps
Compose offline one key away (Alt+O). Choosing offline is announced and remembered for you (`ai/onlineOffer/choice`);
**Don't show this again** (`ui/startScreen/dontShowAgain`) skips the screen on later starts, and File > Start screen...
brings it back. Escape closes it without choosing anything. Every choice works with the keyboard alone.

For the full reference of every provider layer, see [provider operations](#reference-provider-operations-budgets-resilience-local-servers-privacy-and-audit). For what each
provider says it keeps, see the [provider privacy notice](privacy-security.md#reference-provider-privacy-notice).

### Local or cloud

| | Offline (native algorithms) | Local server on this computer | Claude (Anthropic API) | Approved server on another computer |
|---|---|---|---|---|
| **Where requests go** | Nowhere. No request exists. | The server at a loopback address on this computer, for example `http://127.0.0.1:1234`. | `https://api.anthropic.com`, over the internet. | The HTTPS host you added to the allowlist. |
| **Asked first** | Never needed. | Not by default, because the request does not leave the computer. Tick **Ask before contacting model servers on this computer** in the Models panel (*AI providers > Setup*) to be asked every time. | Always, for that destination and model, before the first request. | Always, for that destination and model. |
| **Money** | None. | None charged by MidiGenesis or the server. Requests and tokens are still counted against your budget limits. | Billed by Anthropic to your account. MidiGenesis estimates cost only from prices you enter; without a price the cost is shown as unknown, never as zero. | Whatever that server's operator charges. MidiGenesis does not know. |
| **Kept by the receiver** | Nothing is sent. | Whatever the server's own settings keep, on this computer. A local server can still forward requests elsewhere; MidiGenesis cannot see that. | What Anthropic states in its own terms (quoted in the privacy notice). MidiGenesis cannot verify it. | Unknown to MidiGenesis. |
| **When it fails** | Native errors only. | The task fails with the reason. A rate or spend limit, or overload, pauses the work until you decide. | Same as local; a rejected key moves to your next key-file account only if you set one up. | Same as local. |
| **Saved by MidiGenesis** | The musical work in your workspace project. | The same, plus the use and outcome of requests that reserve a budget (see [Cost](#cost)), and the words of your briefs. | The same as local. | The same as local. |

What is the same for all of them: requests go through one shared pipeline (validation, audit, privacy redaction,
budget, consent, guarded transport). The studio never changes from one provider to another by itself, remote or
local: only you switch, after giving the new provider's consent. When a provider cannot be used, the offline fallback
is always announced: the studio continues offline only with a message that says so and why (never silently). The
Source facts below name the code and tests of both rules. Model answers are not reproducible: sending the same request again can give a
different answer, for Claude and local models alike.

### Two composer surfaces

MidiGenesis has two places where roles compose. They save differently.

- **Composer session panel** (the older dock described in the [composer session guide](quickstart.md#composer-session-panel-mg-221)). It runs
  in memory. Its staged changes live only in the running studio until you approve them; an approval then becomes one
  version of the song. It works without a workspace project.
- **Song session of a workspace project** (Round 3). Everything below in "Modes", "What is saved and when" and
  "Interrupted work" applies here. The plan, tasks, requests, answers, candidates and decisions are stored in the
  project before you see them, and survive closing the app or a crash. You need a workspace project open; features
  that need one (run policy, session controls, cost view, offline fallback, transcripts) say so when none is open.

### Modes

You choose a mode for each song session. The run policy panel shows, before you apply it, exactly what agents may do.

- **Guided.** Every plan and every proposed change needs your approval. No task starts before you approve the plan,
  and a task with a stored candidate is not completed without your decision on it. Only an approved change modifies
  the song, as your own commit against the version the candidate was prepared on.
- **Collaborative.** The session always works on a draft branch, never on main. You approve the plan and a list of
  milestones. Inside an open milestone, a valid result prepared on the current draft version is placed on the draft
  automatically (locks are checked again); anything else waits for you. Main changes only when you merge, after every milestone is approved.
- **Autonomous.** Nothing happens before your explicit start, which records the limits (requests, elapsed time and cost)
  and what happens to results (place valid results on the draft, or hold everything for you). Before every provider
  request the limits are checked; when one is reached, no further task starts. Results go to the draft branch only.
  Main changes only when you promote the draft. If main has changed since the window last showed it,
  **Promote draft** names what changed and asks first; No is the default answer.

In every mode locks always apply, agents never write main, and nothing is sent without consent where consent is
required. Changing the run policy applies to future tasks only: tasks already running, waiting for review or uncertain
keep the policy they started under. Applying a policy never sends a request, starts a task or changes the song.

The session controls are **Start**, **Pause**, **Resume**, **Cancel run** and **Save & close**, each reachable by keyboard
(Alt plus the underlined letter) and with an accessible name. Each one tells you when it is
not available and why. Save & close stops new work, saves a checkpoint of the session branch, closes the studio and records what was
still open. Pause and Save & close keep what you typed (the brief, the provider and the plan text), also when the program stops
afterwards. Reopening never starts or resumes anything by itself: you resume explicitly.

While the composer's run is going, Run controls name it, whichever session the tab showed before, and the buttons act on that run.
**Pause** lets the request already sent finish and keeps its answer; no new request starts until **Resume**. **Cancel run** stops the
request under way once; it may still be charged. "Run cancelled." appears once nothing is under way. Before each request the run also
reads its saved session: when the session is cancelled, closed or can't be read, nothing more is sent. A cancelled run isn't offered by
**Resume interrupted run**. Showing another song or branch stops the run; a paused run waits while you look at another branch. Answers that arrive after that are stored with their own song and branch. Go back there to approve them or to choose **Resume interrupted run**. While the plan of a run waits for your decision, also on another branch, **Resume interrupted run** isn't possible: approve or reject the plan first, or cancel that run.

**Resume** goes on only while the song still holds the music that the run was made from; changed locks don't matter. Otherwise the run
stays paused and Run controls say why. If you close the studio while a run is paused, the studio waits until the run has stopped and its
answers are saved. A run with tools can go on later with **Resume interrupted run** in the Session tab: requests that were answered aren't
sent again without asking you. When a request was sent and its answer got lost, you decide. When another model is chosen than the one the
run worked with, the studio names both and asks first. An answer can be used again only while its request would be the same. When the tools,
the output limit or what the model can do is not as it was, the studio names the roles that would be asked again, says whether that can cost
money and waits for your answer. When the model can't be used, a resumed run stops there and is kept; nothing is made offline in its place.
The same holds for a request that was sent and got no answer, because it may have been charged. The requests that were made for a role before
count towards its call limit for the run. If none is left, the studio says so and sends nothing.

A run that can cost money does not start while the records of an earlier AI run in the song can't be read. The message names the file. You
can still start offline.

If part of a song's records can't be read, MidiGenesis starts or resumes no AI run and asks for no plan in this song, because it can't tell
which requests were already sent and may have been billed. You can still cancel or pause a run, edit, undo, save and export, and generate
offline. What you can do: try again after a moment; close other programs that use the song's folder, such as a cloud program; if it stays,
restore a backup as a new workspace (**File > Restore Backup as New Workspace**).

If MidiGenesis says that a cancelled run could not be saved as cancelled, look at it again after a restart: when the song's records can be
read again, **Resume** may be offered for that run. Nothing is sent by itself. Cancel the run once more if you don't want it.

MidiGenesis can't notice when another program puts an older copy of a song file back. The song then doesn't know the requests that were
sent after that copy, and **Resume** could send them again. If a cloud program keeps your songs in step, close the song before the program
restores or replaces files.

### Routing roles to providers

Each of the 20 composer roles can run offline or use a provider profile (a saved choice of provider, server and model,
with an opaque id such as `pp_1a2b3c4d5e6f7a8b`; it never contains a key, e-mail address or path).

- **Precedence:** a per-task choice wins over a per-role choice, which wins over the default.
- **Offline-only roles:** the revision specialist, the reviewer and the coordinator never consult a model. Routing one
  of them to a provider is refused (`routing.role_offline_only`).
  The revision specialist's patches are deterministic seeded regenerations of the flagged bars with the track's own
  engine, kept only when a re-measure shows the finding shrank; it does not edit notes directly (see the
  [design record](https://github.com/Coastrnaut/MidiGenesis/blob/4dfaf356b78affcf3ca07da1acbfccd75ec0a216/docs/lab/design/orchestration/revision-specialist.md)).
- **No substitution:** if the chosen profile is missing or unavailable, the task fails with the reason
  (`routing.profile_missing`, `routing.profile_unavailable`). Nothing is sent and no other provider, remote or offline,
  is used instead.
- **Recorded:** every dispatch records the profile, the requested model and the model the provider reported.

**Tools a model may call.** When a role uses Claude or a local Qwen model, it can be offered a small, curated set of
MidiGenesis musical tools for that role, never the whole registry. The table currently gives each role at most 16
tools, and the provider bridge refuses more than 20 strict tools in any request. Tools are only of three kinds:
read the song, analyze it, or propose a change. A proposal is stored as a candidate on a new draft branch for you to
review; it never changes the song by itself. There are no shell, file, network or code tools. Roles that never consult
a model get no tools.

**Tool sets by kind of role (MG-611).** Generation roles (melody, harmony, rhythm, bass, percussion, counterpoint,
orchestrator, expression, transition, music theorist) read the part they work on, draft material with the generation
tools of their domain and stage a change with the propose tool; planning roles (lead composer, form, genre) use the
arrangement and MGL tools and propose plan revisions; analysis roles (critic and the analysts) read and measure and
never propose. Every provider role gets a draft check that applies the same validation the session will. In a composer
session, including the AI song flow, a role whose provider supports tools works through a short tool loop (at most 4
provider calls per role, within the session budget) when "Let the AI use musical tools" is ticked (the default); this
makes more requests, about twice the cost. Switch it off for the session, or per role in the Roles panel. The full
table with the reason for each role is in [Role tool sets](../../tests/resources/generated/engineering/rounds/round4/role-toolsets.md).

**Using the tools, step by step (MG-611).**

- **When tools are used.** Only with a provider that supports tool use: Claude, or a local model that reports tool use
  (LM Studio states this per model when the studio detects it; the provider parameters show it as "Tool use"). With
  any other provider, or offline, roles answer with a single request as before, and the switches below change nothing.
- **AI song flow.** "Compose with AI steps" uses tools whenever the connected model supports them. Before the roles
  start, the step says so with its request budget: up to 32 provider calls for the generation, shared fairly between the roles that may use the provider, with the cost note
  "more requests, about 2x the cost". The spend limit of your connection still applies.
- **Composer session.** The Composer session panel (AI composer, Session tab) has "Let the AI use musical tools" in
  "Budgets and provider", ticked by default; it only matters when "Use the selected provider" is ticked too. Every tool
  turn counts against "Provider calls".
- **Roles panel.** In Role settings (View > Roles > Role settings, or the AI roles group of the Panels tab), each role
  has "Offer the role's curated musical tools (propose only)". It is ticked when you pick a provider that supports
  tools and unticked for offline; the note under it repeats the cost (about 2x). Untick it and choose "Save for this
  song" to switch tools off for that role in every session of the song.
- **What the saved role settings do in a run (MG-1313).** They hold in every new run of the roles, from the Session tab
  and from "Compose with AI steps", without "Apply to unfinished tasks":
  - A role that is saved as offline sends nothing. The same holds for a role with 0 requests, for a role that is saved
    with another AI than the one of the run, and for a role whose tasks of this session you handed to offline. The run
    names these roles and the reason when it starts. It never switches to the other AI.
  - "Requests per task" is the most that the role asks for in one run, tool turns included. "Output tokens per request"
    is the most for one answer; 0 leaves the role's own length. A saved number never raises a limit of the run or of
    your connection.
  - A role for which nothing is saved follows the run.
  - If the saved settings can't be read, a run with the AI doesn't start and nothing is sent.
  - A stopped run keeps the settings of its start when you resume it. A role that you have since set or handed to offline
    stays offline too. What it answered before the stop is still used, and nothing new is sent for it. An older version of
    the program can't read the record of a run with an offline role, so it doesn't resume that run and sends nothing for it.
- **Input limit of a role.** With tools, each further request sends the whole conversation again. "Input limit" in Role settings
  sets how much input one task of the role may use in all, as a multiple of its first request (1 to 64; 0 is no limit). The role
  stops before a request that would pass the limit; answers that were already paid for stay, and the rest of its work is done offline.
- **Used more than estimated.** "Cost and tokens" shows for each call whether it used more tokens than were set aside for it, and
  by how much. "not known" means that the call is still open, was never sent, or came back without a token count.
- **The draft check.** Before a role gives its answer or stages a change, it is told to check the draft with the draft
  check tool and fix every issue reported. The check runs the same MGL dry run and lock check as the session (and, if
  asked, compares a metric family with and without the change); it stores and changes nothing.
- **Proposals and locks.** The propose tool only stages the change: it waits for your approval (in the Approvals tab or
  the session's staged changes) like any other candidate. A change that touches a locked track, chord or note is
  refused and nothing is staged. Analysis roles are never offered the propose tool.

### Task map

A song session's plan is a dependency graph of tasks, not 20 separate chats. Each task has a kind, a region (the whole
song or one section's bars) and the role that performs it:

| Stage | Task kind | Role | Waits for (when regions overlap) |
|---|---|---|---|
| Lead plan | form | form specialist | nothing |
| Foundation | harmony | harmony specialist | form |
| Foundation | motif | melody specialist | form, harmony |
| Track and section work | bass | bass specialist | harmony, motif |
| Track and section work | rhythm | rhythm specialist | form |
| Orchestration | orchestration | orchestrator | harmony, motif, bass, rhythm |
| Expression | expression | expression specialist | orchestration |
| Review | review | reviewer (offline only) | expression |

Form, harmony and motif cover the whole song; bass, rhythm, orchestration and expression get one task per section;
review covers the whole song. A task becomes ready only when all its prerequisites have succeeded. A graph that would
contain a cycle is refused. The progress map shows each task's real state; no progress is invented.

This table is the plan of a song session. "Compose with AI steps" adopts the plan and then runs its own list of 13 roles, in
which the harmony, percussion, counterpoint and expression specialists are not included (MG-3517). Its last message names them.
The approval keeps the roles that you ticked. If the generation starts later with **Start generation**, also after a restart, it uses those roles. For
a plan whose approval names no roles, the page shows the boxes and asks you first. Beside the button stands the AI that is asked now,
and the one of the approval when it was another. If the AI changes before you press, nothing is sent and the page names both. The lead composer then takes genre and length from the Brief tab.

### Consent

- **When you are asked:** before the first request to Claude or to any server on another computer, and also to a local
  server if you ticked **Ask before contacting model servers on this computer**. Status checks and model lists count
  as requests too.
- **What you allow:** one destination and one model, for this session (forgotten when MidiGenesis closes) or
  persistently. The consent dialog defaults to deny.
- **Revoking:** this window's request in flight is cancelled and its queued ones never start. A request already on its way in
  another MidiGenesis program is not stopped. Granting again does not restart the refused work; you start it again yourself.
- **Never on your behalf:** reopening a project, resuming a task, switching a task to another provider or choosing
  "retry" never grants consent. Only your answer in the consent dialog does. A request chain for a provider that
  needs consent but has no way to ask is refused before anything is sent (`factory.consent_missing`).
- **Seeing the payload:** in the provider studio, **Show the payload before sending** shows the exact bytes of **Check status**
  and of the test batch in the same window, not of other requests. **Send this
  payload** approves those bytes for one request only; if anything differs at the moment of sending, nothing is sent
  (`payload.mismatch`).

### Cost

- **Prices are yours.** MidiGenesis ships no prices. Enter per-million-token prices from your provider's pricing page.
  Without a price, cost is shown as unknown. With a cost limit set in a workspace project, a request with an unknown
  price is refused; the older in-memory budget asks for your approval instead.
- **No price, no silent send.** A request to a billable model (Claude, or a compatible server that is not on this
  computer) whose model has no input and output price is refused before sending with `budget.price_missing`; nothing is
  sent and nothing is retried. Tick "Send to a billable model without a price" in Provider studio (Cost and budget) to
  allow such requests on purpose; the setting is saved, off by default, and each request it lets through is marked
  `approved-unpriced` with an unknown cost. A local LM Studio server on this computer is not billable.
- **The check before sending is an estimate.** Limits are checked against a preflight estimate: an input estimate from
  the length of the text (about one token per two characters, not a count from the provider), the full output limit
  and, with a price, the cost of both. The provider can count more input tokens than the estimate (up to about 20 % more
  in the recorded MG-286 Claude run), so a limit can be passed by that much.
- **Where the limits hold.** Every page follows the limits of the provider studio and the request and token limits of the
  [advanced parameters](#automatic-parameters-mg-588); the smaller value holds. All pages count together: the
  Create page with *Vary*, *Regenerate* and edits of a selection, the tab **AI verbs**, the composer session with resumed runs, *Generate >
  Compose...*, the connection test, the status check and the test batch. A request that is still on its way counts at its estimate, so
  two pages never pass a limit together; the second one is refused, not kept waiting.
  With a connected Claude model you have a limit without setting one: 50 requests and 2,000,000 tokens for all pages together.
  Raise them in the advanced parameters if a long composer run needs more.
  The window's count begins when you open the studio, and again when you press Start a new count. A changed limit, price,
  account, model or song does not start it again; a composer run that is going keeps the limits it started with. A second
  window has a count of its own, and so has a local model.
  A paid request in a song with a song folder also counts what the song used in its earlier studio windows since the studio
  first checked this limit, the last renewal or the last time you pressed Start a new count beside the limits, whichever is
  latest, so closing and opening the studio makes no room (see Cost and token view below). Changing a limit never starts a new
  count; raising one gives room. Start a new count counts the open song and this window (finished test batches included) from 0
  again; what was spent stays spent, a request still on its way counts until its answer is there, a test batch until you get
  its results, and the other counts stay. If the open song has no song folder, it counts all songs without one from 0 again.
  If the studio keeps saying that the cost record for songs without a song folder can't be opened, also after a restart of the
  computer, move that file to another place; then Start a new count works.
  If this computer's clock was wrong, set it right; if the studio still refuses, Start a new count counts the song from 0 again.
  When this window has the song read-only (another studio window or another program, such as the MCP server, has it open,
  you chose Open read-only, or its file is damaged), it doesn't send the song to a model that charges per request: if another
  window or program has the song open, send from that window, or close the window or program; then close this window too,
  start the studio again and open the song. A damaged song stays read-only: restore a backup as a new workspace (File >
  Restore Backup as New Workspace). Check status, the test batch, a model on this computer and Claude Code are not affected.
  With a cost limit, a request without a known price blocks the later ones, also after you enter a price: remove the cost limit.
  A test batch that is still open counts until you get its results, also after you open the studio and its song again.
  When the advanced parameters cannot be read, nothing paid is sent until you connect the model again.
  Claude Code has its own usage limits.
- **When a limit stops a composer run**, the remaining roles work offline. The session says how many, which ones and why
  before you approve anything, also after you close and open the studio, and the changes made offline are marked in the list.
  Nothing is asked again by itself. A run that you continued with
  **Resume interrupted run** stops at the limit instead: nothing is made offline, the session says so, and you can resume it again
  when the limit allows requests. Answers that the song already holds are used even when the run has no calls left. If a role needs
  another request then, the run stops there and names the role. If a request got no answer, Resume asks you first whether to send it again.
- **Reserve before sending.** With a workspace project, every other attempt first reserves its preflight estimate (one
  request, the input estimate, the full output limit and, with a price, the estimated cost) in the project, in one save.
  If any session or role limit could be crossed, the attempt is not sent (`budget.persistent_refused`). If the
  reservation cannot be saved, nothing is sent either (`budget.persistent_unavailable`).
- **Settle after the answer.** The recorded spend uses the usage the provider reports, priced with your prices; it
  replaces the reservation. Without reported usage, an attempt that was sent stays charged at its reservation.
- **Cost and token view.** It also lists **Check status**, the connection test and *Generate > Compose...*. The test batch
  of the provider studio is not in it; the provider studio counts that. **Stop the batch** asks the provider to stop it: requests
  that it has already begun may still finish and be charged, so the batch stays open, and says so, until the provider has ended it.
  **Stop** and **Get the batch results** use the account that sent the batch, also when you have chosen another one since. The requests of Claude Code
  are not in it either. It lists every attempt of a budget period with where each number comes from (reported by the
  provider, or the reservation as an estimate) and the remaining caps per session, role and provider. Totals that
  include an unknown cost are lower bounds. Restarting the studio or opening a new window does not make room under your
  limits: a paid request counts what the song used in all its studio windows since the studio first checked this limit, the
  last renewal or the last Start a new count, whichever is latest. Requests to Claude and to a local model are counted apart. Songs without a song folder share one count,
  which goes on after a restart. A song folder that you make later starts its own count at 0. The test batches of the Provider studio keep their own count. Only an
  explicit renewal opens a new period, and the old period stays listed; the studio itself has no renewal action, so in the
  studio the way to count again from 0 is Start a new count. A copy of the song folder carries what the song had used and then
  counts on its own, so each copy has the remaining room again; restoring an older backup of the song brings back its older
  count, without the requests made after the backup.
- **Estimates only.** Your provider's own console is the authoritative bill.

### What is saved and when

This is the actual behaviour of a song session in a workspace project.

| Moment | What is stored in the project | What you see |
|---|---|---|
| You assign a task to a role and provider | The assignment, in the task's assignment history | The task with its provider profile |
| Before a request is sent | The request intent, its budget reservation and a journal entry, in one save; if saving fails, new requests pause (`ws.journal.persistence`) | Nothing is sent until this save succeeds |
| The request is sent | A dispatch mark, saved before the request leaves | The task is running |
| An AI verb request (Create, Ask, Section edit, Global change) is sent | On the Claude API route: its budget reservation and dispatch mark in the song's provider ledger, saved before it leaves. On the Claude Code route: one line in the song's `started.jsonl` before Claude Code starts, and one in its `calls.jsonl` when the call ends. If either route can't save the record of a finished call, the panel says so and sends nothing more until it is saved. Neither keeps a journal entry (MG-4610) | The send's outcome in the AI panel |
| A tool-loop turn | A record before every model turn and after every answer; each tool call is bracketed by start and result records | Progress of the tool loop |
| A valid answer arrives | The candidate (the complete proposed version), the proposal, usage and the task's waiting-for-review state, in one save | The candidate appears only after this save |
| An answer fails validation | The failure code and usage only; no answer text | The task failed with the code |
| An answer of Vary, Regenerate or Revise with AI, or of a revision request, is refused | Its notes, the reason in words and the code, before the next request is sent; no answer text. An answer that could not be read leaves its reason only | The reason and "AI activity, Refused AI answers", where the notes are listed |
| You approve, reject or revise | One decision record and event; an approved change is your commit against the candidate's base version, refused if the song changed meanwhile (`ws.service.stale`) or a lock is touched | The new version, or the reason it was refused |
| Every 10 seconds while there are unsaved changes | A checkpoint (default interval; 2 to 60 seconds) | Nothing; work survives a crash up to the last checkpoint |
| Save & close | New work paused, the list of open tasks, and a close checkpoint when the studio has closed | The studio closes; if it can't (the song can't be saved, or you go back at a question), Run controls say that it stayed open, and that the run is paused when it is |
| The app stops while a request is out | Nothing more; on reopen the dispatched request is marked uncertain and stays charged at its reservation | See "Interrupted work" |
| You reopen the project | Recovery marks running tasks interrupted or uncertain; it sends, retries and resumes nothing | The resume overview |

Without transcripts, the full text of the prompts and answers of the Claude API and of a local server is not stored in the
project. Encrypted transcripts (Tools > Transcripts) are off by default. When you switch them on for a song, one encrypted copy of each request and answer is kept in that song. The words of your
briefs and of **AI Regenerate**, **AI Vary** and **AI Revise**, and the text of refused and unfinished plans are kept in the song, and every answer of Claude Code and of the Claude API in the tab **AI verbs** in your application data folder; see
[text that is kept without transcripts](privacy-security.md#text-that-is-kept-without-transcripts).
Deleting transcripts never deletes musical work, versions, candidates or the audit record of each request.

### Interrupted work

When you reopen a project with unfinished provider work, nothing is sent. The resume overview lists, each with the
choices that apply:

- **Requests with an unknown outcome** (sent, but no answer was saved). The provider may already have processed and
  billed it. You can retry it only after confirming the possible duplicate charge (`ws.toolloop.confirmation` refuses a
  retry without that confirmation), or abandon it. A retried request is a new answer that may differ from the lost one.
  Agents cannot decide this for you (`ws.toolloop.not_permitted`).
- **Interrupted tool loops.** They resume from their last saved step. Saved answers and tool results are reused, so only
  turns that were never answered are requested again. A tool that can change the project (propose) is never run
  twice; if its result was lost, the model is told so instead.
- **Provider pauses** (rate limit, spend limit, overload). The project can store such a pause, but the studio does not do
  so yet, and this list stays empty. The request fails with its reason. The studio repeats nothing by itself: you start
  the work again, continue offline, or switch to another provider yourself (after its consent).
- **Continue offline.** After a provider failure, the composer offers to continue unfinished tasks with the native
  algorithms. It is an offer only, blocked while a request of that task has an unknown outcome.
- **Provider handoff.** You can move a role's unfinished tasks to another provider or offline. The preview shows what
  the new provider would work from (the stored task context, never an earlier provider conversation), which tasks stay
  (done, in progress, unknown outcome, offline-only role) and the remaining budget. Applying rechecks consent and
  budget. Nothing is sent and no task is restarted by the handoff itself.
- **Exhausted budget.** Renewing opens a new budget period with limits you set; earlier spending stays visible.

### What real runs have shown

These are the recorded real provider runs through this pipeline on 2026-12-01, with the owner's approval and a hard
spending cap. They are pipeline checks, not quality evaluations.

- **Smoke run (MG-496).** One request plan per provider: Claude (`claude-opus-5-5`) needed one repair turn and was then
  accepted; the local `qwen/qwen3.8-27b` server was accepted on the first request. Both plans were validated, composed
  to MIDI, and an offline replay of the recorded answers reproduced the MIDI byte for byte. One fixed brief, one run per
  provider. Evidence: `.autonomy/evidence/MG-496/real-notes.md`.
- **Crash and resume (MG-494).** A bass specialist tool loop was killed twice on purpose, with each provider. After
  reopening, nothing was sent until a person retried the unknown turn with the duplicate-charge acknowledgement; an
  agent's attempt to decide was refused. The resumed loop reused the saved first turn and tool result and re-sent only
  the lost turn. Neither model called the propose tool, so the "lost proposal" path was not exercised by a real model.
  Evidence: `.autonomy/evidence/MG-494/real-notes.md`.
- **Plan only versus tool use (MG-375).** A reduced comparison: 7 of the 140 windows of a five-minute study went to the
  provider, the rest were composed natively. Claude made 0 tool calls when offered three read-only evaluation tools
  (the definitions added about 630 input tokens per request); Qwen made 13 tool calls in 15 requests. Because so few
  windows came from the provider, the metric differences do not isolate an effect of tool use. Evidence:
  `.autonomy/evidence/MG-375/real-notes.md`.

Mock providers in tests are labelled "protocol test, not a real model" and are never reported as model results.

### Limitations

- Every edit you make in the studio is its own undo step, even when several edits are saved together.
- Cost figures are local estimates from your prices; MidiGenesis cannot see your provider's bill.
- What a provider or a local server keeps is outside MidiGenesis's control; the privacy notice quotes the providers'
  own statements and says what is unknown.
- The real runs above are single, small runs; they show that the pipeline works with both providers, not how good the
  music is.

### Related guides

- [Provider operations](#reference-provider-operations-budgets-resilience-local-servers-privacy-and-audit): every pipeline layer, budgets, failover, audit, transcripts and resume
  in reference depth, including [resume after an interruption](#resume-after-an-interruption-mg-494).
- [Provider privacy notice](privacy-security.md#reference-provider-privacy-notice): recipients and what each provider says it keeps.
- [Composer session panel](quickstart.md#composer-session-panel-mg-221): the older in-memory session dock.
- [Workspace command line](../cli/README.md#reference-song-workspace-command-line): workspace projects from the command line.
- [API and MCP setup](../mcp/README.md#api-and-mcp-setup): enabling providers and the MCP tool server.

### Source facts

Each row names where the statement is implemented and a test that covers it (checked by
`mg_repo_check guide-facts --guide ai-composer`, CTest `docs.guide_ai_composer`).

| Claim | File | Symbol | Test | Code |
|---|---|---|---|---|
| One rule decides whether consent is required | `include/midigenesis/ai/consent_policy.h` | `consentRequired` | `tests/unit/test_consent_policy.cpp::ruleTable` | - |
| Loopback servers are exempt by default and can be required | `include/midigenesis/ai/consent_policy.h` | `LoopbackConsent` | `tests/qt/test_consent_gate.cpp::defaultPolicyKeepsLoopbackExemption` | - |
| The Models panel offers the local consent setting | `src/gui/panels.cpp` | `Ask before contacting model servers on this computer` | `tests/qt/test_consent_gate.cpp::policyPersistsAndCapabilitiesAgree` | - |
| A chain needing consent without a way to ask is refused | `src/qt/provider_factory.cpp` | `factory.consent_missing` | `tests/qt/test_provider_factory.cpp::realClaudeWithoutConsentSourceIsRefused` | `factory.consent_missing` |
| Revocation is final; regranting does not restart work | `include/midigenesis/qt/consent.h` | `class ConsentGatedProvider` | `tests/qt/test_consent_gate.cpp::revocationIsFinalEvenAfterRegrant` | - |
| Resuming never grants consent | `include/midigenesis/orchestration/resume_routing.h` | `ResumeRouter` | `tests/qt/test_consent_gate.cpp::resumeNeverReauthorizes` | `orch.resume.consent` |
| The consent dialog defaults to deny | `src/gui/consentdialog.cpp` | `ConsentDialog::ConsentDialog` | `tests/gui/test_consent_dialog.cpp::showsEverythingAndDefaultsToDeny` | - |
| An approved payload is sent byte for byte; a changed one is refused | `src/qt/payload.cpp` | `payload.mismatch` | `tests/qt/test_payload_inspector.cpp::changedPayloadIsRefused` | `payload.mismatch`, `payload.not_approved` |
| Every request passes one factory pipeline | `include/midigenesis/qt/provider_factory.h` | `validation -> audit` | `tests/qt/test_provider_factory.cpp::layerOrderClaudeFullChain` | - |
| Guided mode needs plan and patch approval | `include/midigenesis/orchestration/guided_mode.h` | `class GuidedMode` | `core.guided_mode` | - |
| Collaborative mode works on a draft with milestones | `include/midigenesis/orchestration/collaborative_mode.h` | `class CollaborativeMode` | `core.collaborative_mode` | - |
| Autonomous mode records limits at an explicit start | `include/midigenesis/orchestration/autonomous_mode.h` | `AutonomyLimits` | `core.autonomous_mode` | `orch.auto.not_started`, `orch.auto.limit` |
| Autonomous result handling: stage valid or hold all | `include/midigenesis/orchestration/autonomous_mode.h` | `AcceptancePolicy` | `test_autonomous_sqlite` | - |
| Run policy changes apply to future tasks only | `include/midigenesis/orchestration/run_policy.h` | `class RunPolicyService` | `tests/gui/test_run_policy_panel.cpp::boundariesMilestonesFutureOnlyReopen` | - |
| Run controls stop the run that is sending; its saved session is checked before each request | `include/midigenesis/orchestration/run_send_gate.h` | `class RunSendGate` | `tests/gui/test_run_controls_stop_sends.cpp::cancelInTheFirstRequest` | - |
| Session controls and save & close | `include/midigenesis/orchestration/session_controls.h` | `saveAndClose` | `tests/gui/test_session_controls_bar.cpp::lifecycleCloseReopen` | - |
| Routing precedence task > role > default | `include/midigenesis/orchestration/routing.h` | `enum class RouteSource { Default, Role, Task }` | `tests/unit/test_role_routing.cpp::precedenceAndSources` | - |
| Offline-only roles cannot be routed to a provider | `src/orchestration/routing.cpp` | `mayUseProvider` | `tests/unit/test_role_routing.cpp::defaultAppliesOnlyToProviderRoles` | `routing.role_offline_only` |
| A missing or unavailable profile fails without substitution | `src/orchestration/routing.cpp` | `routing.profile_missing` | `tests/unit/test_role_routing.cpp::unavailableFailsSafelyWithoutSubstitution` | `routing.profile_missing`, `routing.profile_unavailable` |
| Revision specialist, reviewer and coordinator never consult a model | `src/orchestration/roles/role.cpp` | `"coordinator", "Coordinator"` | `tests/unit/test_role_routing.cpp::tableValidation` | - |
| At most 16 tools per role in the curated table | `include/midigenesis/orchestration/role_tools.h` | `kMaxRoleTools = 16` | `core.role_tools` | - |
| A tool-capable provider runs a role through a bounded tool loop | `src/orchestration/roles/role.cpp` | `class LoopBudgetGuard` | `core.role_tool_use` | - |
| A tool loop makes at most 4 provider calls per role by default | `include/midigenesis/orchestration/role_tool_session.h` | `kDefaultRoleToolTurns = 4` | `core.role_tool_use` | - |
| At most 20 strict tools per request | `include/midigenesis/ai/toolloop.h` | `kMaxStrictTools = 20` | `tests/unit/test_mcp_role_tools.cpp::allRoleSetsValidate` | - |
| Tool classes are read, analyze and propose; propose only stages | `include/midigenesis/mcp/role_tools.h` | `classifyTool` | `tests/unit/test_mcp_role_tools.cpp::toolLoopStagesProposalOnly` | - |
| A tool not offered never runs | `include/midigenesis/mcp/role_tools.h` | `buildRoleClientTools` | `tests/unit/test_mcp_role_tools.cpp::notOfferedToolNeverRuns` | - |
| The composer session's tools switch is on by default with its cost note | `src/gui/composer_session.cpp` | `Let the AI use musical tools` | `tests/gui/test_composer_role_tools.cpp::toolsSwitchDefaultsOn` | - |
| Switched off, a session sends no tools | `src/gui/composer_session.cpp` | `params_.useTools` | `tests/gui/test_composer_role_tools.cpp::switchedOffSendsNoTools` | - |
| The Roles panel switch follows the provider and shows the cost note | `src/gui/role_config_panel.cpp` | `Offer the role's curated musical tools (propose only)` | `tests/gui/test_composer_role_tools.cpp::rolesPanelDefaultsAndNote` | - |
| The draft check validates and lock-checks without storing anything | `src/orchestration/song_tools.cpp` | `song.check_draft` | `core.role_tool_use` | - |
| A proposal touching locked material is refused and nothing is staged | `src/orchestration/song_tools.cpp` | `touching locked material` | `core.role_tool_use` | - |
| Task kinds map to roles | `src/orchestration/tasks/task_dag.cpp` | `roleForTaskKind` | `core.orchestration_tasks` | - |
| Prerequisite kinds of each task kind | `src/orchestration/tasks/task_dag.cpp` | `prerequisiteKinds` | `core.orchestration_tasks` | - |
| The song plan per section | `include/midigenesis/orchestration/task_dag.h` | `planSongDag` | `core.orchestration_tasks` | - |
| Budget reservation refused before sending | `src/workspace/provider_budget.cpp` | `budget.persistent_refused` | `tests/workspace_qt/test_provider_budget_sqlite.cpp::twoHandlesCannotOverspend` | `budget.persistent_refused` |
| A billable request without a price is refused unless the person allows it | `src/ai/keys/budget.cpp` | `kPriceMissingCode` | `core.budget_price_missing_admission` | `budget.price_missing` |
| The spend preflight is an estimate, not a provider count | `include/midigenesis/ai/budget.h` | `kPreflightEstimateLabel` | `core.budget_estimate_vs_recorded` | - |
| No send when the reservation cannot be saved | `src/workspace/provider_budget.cpp` | `budget.persistent_unavailable` | `core.provider_budget_standalone` | `budget.persistent_unavailable` |
| Renewal opens a new budget period | `include/midigenesis/workspace/provider_budget.h` | `renewSession` | `tests/workspace_qt/test_resume_routing_sqlite.cpp::retryChainAndRenewalOnFile` | - |
| The cost and token view reads stored rows only | `include/midigenesis/workspace/cost_token_view.h` | `costTokenView` | `core.cost_token_view` | - |
| The cost view survives reopening | `src/gui/cost_token_panel.h` | `class CostTokenPanel` | `tests/gui/test_cost_token_panel.cpp::showsLedgerAcrossReopen` | - |
| Request intent and reservation saved before sending | `include/midigenesis/workspace/request_journal.h` | `recordIntent` | `core.workspace_intent_standalone` | `ws.journal.persistence` |
| A result is available only after its receipt is saved | `include/midigenesis/workspace/request_journal.h` | `recordReceipt` | `core.workspace_receipt_standalone` | - |
| Recovery marks dispatched requests uncertain and sends nothing | `include/midigenesis/workspace/request_journal.h` | `recover()` | `core.workspace_inflight_standalone` | - |
| Interrupted attempts stay charged after restart | `include/midigenesis/workspace/provider_budget.h` | `class ProviderBudgetLedger` | `tests/workspace_qt/test_provider_budget_sqlite.cpp::interruptedAttemptsRecoverAsUncertain` | - |
| Durable tool loop records every step | `include/midigenesis/workspace/durable_tool_loop.h` | `runDurableToolLoop` | `tests/workspace_qt/test_resume_routing_sqlite.cpp::toolLoopResumesAfterReopenAtEveryPoint` | - |
| An unknown turn needs the person and the charge acknowledgement | `include/midigenesis/workspace/durable_tool_loop.h` | `resolveUnknownTurn` | `core.resume_routing_standalone` | `ws.toolloop.confirmation`, `ws.toolloop.not_permitted` |
| Checkpoint every 10 seconds by default | `include/midigenesis/workspace/checkpoint_scheduler.h` | `kDefaultCheckpointIntervalMs = 10000` | `core.workspace_checkpoint_standalone` | - |
| Approval is a commit against the base version; stale is refused | `include/midigenesis/workspace/document_bridge.h` | `approve(` | `core.workspace_document_bridge_standalone` | `ws.service.stale` |
| The resume overview is read-only | `include/midigenesis/orchestration/resume_routing.h` | `resumeOverview` | `core.resume_routing_standalone` | - |
| Provider pauses are stored and resolved by the person | `include/midigenesis/workspace/provider_pause.h` | `class ProviderPauseLog` | `tests/workspace_qt/test_provider_budget_sqlite.cpp::pendingPauseSurvivesRestart` | `ws.pause.not_authorized` |
| The studio never switches provider by itself, remote or local; the switch is refused and announced | `include/midigenesis/ai/online_offer.h` | `requestSwitch` | `tests/core_standalone/online_offer_check.cpp::switches` | `offer.switch_refused` |
| The offline fallback is always announced with its reason | `include/midigenesis/ai/online_offer.h` | `fallback(FallbackReason r)` | `tests/core_standalone/online_offer_check.cpp::fallbackAnnounced` | - |
| Continue offline is an offer chosen by the person | `include/midigenesis/orchestration/offline_fallback.h` | `chooseOffline` | `tests/gui/test_offline_fallback_panel.cpp::listChooseAndReopen` | - |
| Provider handoff previews then applies with consent and budget rechecks | `include/midigenesis/orchestration/provider_handoff.h` | `applyHandoff` | `tests/gui/test_provider_handoff_dialog.cpp::previewConsentApplyReopen` | `orch.handoff.consent`, `orch.handoff.budget` |
| Failover pauses on rate and spend limits | `include/midigenesis/ai/failover_policy.h` | `decideFailover` | `core.failover_policy_standalone` | - |
| The legacy composer panel stages in memory until approval | `src/gui/composer_session.h` | `class ComposerSessionService` | `tests/gui/test_composer_session.cpp::offlineJourneyFromPlan` | - |
| Transcripts are off by default and deletion keeps music | `src/gui/transcript_controls.h` | `class TranscriptControlsDialog` | `tests/gui/test_transcript_controls.cpp::deletionKeepsSongCandidateHistoryAndAudit` | - |

## Reference: Provider operations: budgets, resilience, local servers, privacy and audit

MidiGenesis works fully offline, and since the owner amendment of 2026-12-01 (MG-585) the studio offers AI generation
first with an announced offline fallback. This guide covers what happens once a user accepts the offer and enables a model
provider (Claude over the official API, a local OpenAI-compatible server such as LM Studio, or an
approved compatible HTTPS host). Every provider request goes through the same guarded transport
(networking policy, consent, TLS, no redirects). Mock providers only exercise protocols; they are never
reported as real model results. Real-model validation is owner-run (MG-181).

For a task-oriented overview (local or cloud, modes, role routing, what is saved when, interrupted work), read the
[AI composer guide](#ai-composer-guide) first.

### One provider pipeline for every request (MG-482)

Every part of the studio that can ask a model uses the same pipeline from one shared provider factory: Compose
with a model plan (Claude or the local server), the composer session (and the orchestration coordinator it
drives), the provider studio's Check status, and the Models panel's connection test (the Models panel is the
*AI providers > Setup* tab in the default studio; *View > Panels > Models* opens it). The developer smoke and
hybrid-run tools use it too. Each request passes these layers, in this order:

1. **Validation.** Malformed requests stop here, before anything is counted or sent. Malformed tool calls in an
   answer are reported as a malformed response.
2. **Audit (MG-180).** A hash-only record of every exchange (provider, model, request/response hashes, usage,
   failure code). The redacted text is kept only when you enable transcripts.
3. **Privacy (MG-179).** Paths, e-mail addresses, keys and personal terms are redacted. A text that is too long is
   refused before anything is booked or sent (`privacy.text_too_long`); it is never cut. The limits are in
   [the privacy guide](privacy-security.md#long-texts).
   This now also applies to Compose and to the composer session.
4. **Budget (MG-176).** Session limits where you set them. Where none are set, the layer only keeps the ledger:
   it never retries a rate-limited request automatically, so no feature sends more requests than before.
5. **Consent (MG-171).** Remote destinations (Claude, approved compatible HTTPS hosts) are never contacted without
   your session or persistent grant for that exact destination and model. A local server on this computer
   (loopback) needs no consent, as before. If a remote provider has no consent source at all, the pipeline is
   refused and nothing is sent.
6. **Account failover** (Claude with key-file accounts, on Compose and Check status). It switches accounts only
   when a key is rejected (HTTP 401/403), never on rate limits (429), spend limits or overload (529).
7. **Adapter and guarded transport.** The network policy (offline mode until a provider is enabled, loopback,
   allowlist, DNS (domain name system) and TLS checks, no redirects) is applied before any connection exists.

#### Online-offer default (MG-585)

Before any of these layers runs, the studio-level rule `mg::ai::OnlineOfferPolicy` (Qt-free, in `mg_core`) decides
whether a provider path may start at all. The studio offers AI generation first; nothing is contacted before the person
accepts the offer in this session for one named provider (`offer.not_accepted`), a stored earlier choice never allows
contact by itself, and the MG-486 consent rule still applies (`offer.consent_missing`). Every move to offline is always
announced with a reason id (`declined`, `stored_offline`, `connection_failed`, `provider_refused`, `consent_revoked`,
`switch_refused`, `not_configured`), a message and a retry hint, once per transition. An automatic switch to another
provider, remote or loopback, is refused (`offer.switch_refused`) and falls back offline with the `switch_refused`
announcement; the MG-493 "switch provider" pause choice stays a person's choice and needs the new provider's consent.
Only a request that never left the process may be resent automatically; uncertain requests never are (MG-494). The
connect flows (MG-587..591) and the start screen (MG-586) call this policy; the probe
`mg_repo_check offline-probe pre-acceptance` checks the launched studio with the offer pending.

A source check enforces this: only the factory may create the Claude or OpenAI-compatible adapters, and only the
guarded transport may create network objects (`mg_repo_check architecture`, ADR 0007).

#### Provider profiles and role routing (MG-483, MG-484)

Every complete provider choice you save in the Models panel is remembered as a **provider profile**. A profile has
an opaque id such as `pp_1a2b3c4d5e6f7a8b` and names the provider kind, the server origin (for example
`https://api.anthropic.com` or `http://127.0.0.1:1234`), the model and its declared capabilities. It never
contains a key, token, e-mail address or file path. The same provider and model give the same id on any computer.
If a song refers to a profile that is not configured on this computer, MidiGenesis names the provider, server and
model and tells you to configure it or choose another provider. That work stays offline until you do.

When you open or import a song that was made with a provider that is not set up on this computer, the studio names it
(kind, address, model) and says what to do. The song opens as usual, nothing is contacted and your settings stay as they
are. A draft that holds no choice of its own names the choice recorded on the song's main line. A recorded choice that
cannot be read is named by its code.

Each of the 20 composer roles can be routed to offline (native algorithms) or to a profile, with a default for the
other roles and per-task overrides. Roles that never consult a model (revision, reviewer, coordinator) always run
offline. If the chosen profile is missing or unavailable, the task fails with the reason. MidiGenesis never switches
to another provider by itself. Every dispatch records the profile, the requested model and the model the provider
reported. The routing table is stored in your user settings. Editing it in the studio comes with the provider
routing workspace (MG-485+).

#### Consent on every path (MG-486)

One rule decides whether MidiGenesis must ask before contacting a model server. It covers composing, composer
sessions, the provider studio check, the Models panel connection test and model lists.

- Claude always needs your consent for its destination and model.
- A compatible server on another computer always needs it.
- A server on this computer (loopback, for example LM Studio at `127.0.0.1`) needs no consent by default, because
  the request does not leave the computer. A local server can still forward requests elsewhere. If you want to be
  asked for local servers too, tick **Ask before contacting model servers on this computer** in the Models panel.
  The setting is saved with your provider settings, and local servers are then treated exactly like remote ones.

Status checks and model lists are not exempt, because they contact the server too. Without consent nothing is sent.
Composing asks you with the consent dialog. A check or model list that has no consent is refused, and the reason is
shown.

Revoking cancels this window's request in flight and its queued ones. A request already on its way in another MidiGenesis
program is not stopped; a running Claude Code request of this window is stopped too. A line below the buttons says what was
taken back, and why if it could not be stored. Granting consent again does not reopen work that was already refused. That work starts again only
when you start it, and it works at once, without a restart. A "this session" answer is forgotten when MidiGenesis closes. Reopening a project or resuming a task never grants consent on your
behalf. Only your answer in the consent dialog does, which the architecture check enforces (rule
`consent-grant-user-sites-only`).

### Connect Claude in one step (MG-587)

Owner decision 2026-12-01: connecting Claude takes only the API key. Open **Connect Claude**, paste the key and press
**Connect**. The dialog has one field (the key is masked and never shown again), the consent statement and the Connect
button. Pressing Connect is the consent: it allows MidiGenesis to send the key to the official Claude API
(`api.anthropic.com`, secure connection only) to check it.

What happens on Connect:

1. The key's shape is checked on this computer. A malformed key sends nothing.
2. The key is checked with the official model list (`GET /v1/models`, up to 10 pages of 1000). This uses the
   same guarded transport and network policy as every other provider request. It admits only the official origin.
   Listing models generates no tokens.
3. The newest Opus model the key can use is chosen by the provider's own model line, lifecycle, release date and list
   order. No model id is built in. **Pinned model:** if you pin a model id in AI settings (*Pinned Claude model id*,
   stored as `providers/claude/pinnedModel`; empty by default), Connect uses exactly that model when the key lists it
   and it is not retired, whatever its line, and skips the newest-Opus choice. If the key cannot use the pinned model,
   Connect stops with *pinned model unavailable*: nothing is stored and no other model is chosen. The connect check
   tool takes the same pin as `real_validation connect --pin-model <id>` and records `pinned_model` and
   `model_id_used`.
4. The key is stored in Windows Credential Manager (`MidiGenesis/claude-api-key`) and nowhere else.
5. Your consent is recorded for the official destination and that model. You can revoke it later.
6. The provider settings switch to Claude with that model. The network allowlist gains `api.anthropic.com`, and
   nothing is removed from it. The provider profile is written. The status line then reads "Connected: <model>".

If any of steps 4 to 6 fails, everything is rolled back. The previous key, consent and settings stay as they were.

Errors are typed, and none of them repeats the key:

| Error | Meaning |
|---|---|
| key format | Not shaped like a Claude key. Nothing was sent. |
| invalid key | Claude rejected the key (401): it is invalid, revoked or expired. |
| no access | The key has no permission (403). |
| network | Claude could not be reached: network, TLS or the policy refused it. |
| rate limited | Claude answered 429 or 529. Press Connect again later; nothing is retried automatically. |
| provider error | Claude answered with another error, such as billing or a server error. |
| malformed | The model list could not be understood, or did not end after 10 pages. |
| no models | The key can use no models. |
| no Opus | No Opus model is available. The dialog offers the best available model, and you must accept it with a second button. |
| store failed | Credential Manager or the settings could not be written. Everything was rolled back. |
| cancelled | You stopped the check. Nothing was stored. |
| pinned model unavailable | The pinned model is not listed for the key, or retired. Nothing was stored; pin another model or clear the pin. |

With a pinned model, an answer is used only when it names exactly that model. An answer from another model
(`connect.served_model_mismatch`) and an answer that names no model (`connect.served_model_not_reported`) are not used;
the window then sends nothing more until you connect again. The tokens of that answer still count, because it was billed.
When the model that answered has no price in your price table, or gave no name, the highest possible cost of the request counts.
This also holds for a batch. The chosen model's name with a date behind it costs the chosen model's price.
The answer is kept: under "Refused AI answers" in AI activity, behind "Show refused plan", in "Kept AI plans", or in the
window that asked. The message names both models; the list "Kept AI plans" shows only the date and time. Nothing of the answer
reaches the song unless you use it.
Two routes do not have this check yet: a batch of requests and Claude Code.

Other features reuse the flow through `mg::gui::ConnectClaudeDialog::forStudio()` or, without a window, through the
Qt-free `mg::ai::ClaudeConnector` with the service ports `mg::qt::HttpClaudeModelsPort` and
`mg::qt::StudioConnectCommitPort`. The tests use a scripted mock transport, labelled mock, and never count as a real
connection. The first real connect was the real provider connect check (MG-607, 2026-12-02/03, under an owner spend
cap): one paste-key connect with `claude-opus-5-5` (one model-list request), recorded in
`.autonomy/evidence/MG-607/real-claude-connect/result.json`.

### Automatic parameters (MG-588)

You never have to type a model parameter. When Claude connects (MG-587), or a local model is detected (MG-589),
MidiGenesis derives each value in this order:

1. what the provider reports about the model (the Claude model list fields `max_input_tokens`, `max_tokens` and
   `capabilities`, or the context length the local server reports)
2. a documented table of Claude model families, cited in `docs/lab/engineering/research/studio-research-notes.md`
3. a conservative default

**Declared, not probed.** Capability checks (tool use, structured output, system prompt, output limit) use the
*declared* capabilities: what the adapter states for the provider kind and settings, the Claude model list and the
documented model table, or the local server's flags. MidiGenesis sends no probe request to test them. A request the
declared capabilities do not cover is refused before sending ("this provider does not declare tool use support"); a
model that does not honour a declared capability fails on its first real request with a typed failure. The Models
panel and Provider studio label them *Declared capabilities*; the key `capabilities` in session audits and provider
profiles keeps its name and means declared capabilities.

| Parameter | Claude default | Local default |
|---|---|---|
| Context window | from the model list | from the server; unknown means no pre-send check |
| Output limit per request | 8,192 tokens, never above the model maximum or a quarter of the context | a quarter of the loaded context, at least 8,192 and at most 32,768 tokens (half, at least 16,384, for a model the server reports as reasoning); a quarter of the context (at least 1,024 tokens) always stays for the input; 8,192 when the context is unknown |
| Effort | medium, when the model offers it | not sent |
| Structured output, tool use | from the model list; on | the server's flags; on |
| Timeout | 120 s | 60 s plus the output limit at 40 tokens per second, 300 to 900 s |
| Request limit (window and song) | 50 | no limit |
| Token limit (window and song) | 2,000,000 | no limit |

Why the local output limit is larger: a local reasoning model spends most of its output on reasoning before it answers.
In the measured MG-375 runs the owner's local model at a 66,048-token context often filled an 8,192-token limit, so a
limit of 4,096 would cut most AI song and AI action replies short. For that context the limit is 16,512 tokens (32,768
when the server reports a reasoning model), and the timeout grows with it (472 s and 879 s). The AI song plan request
and the AI actions use this limit. The Claude limit stays at 8,192: the model's own maximum is far higher, but a modest
cap keeps cost predictable, and it is already twice the 4,096 at which MG-375 saw Claude answers cut off.

Open **Advanced parameters** in the Connect Claude dialog to see every value with its source. The source is one of:
from the Claude model list, reported by the local server, from the documented model table, MidiGenesis default, or
your setting.

You can change any value except the model's own output maximum. Then press **Apply**. A value that does not fit is
refused with a message and changes nothing. **Reset to automatic** removes your settings.

Your settings are kept separately for Claude and for local models. They are checked again when the model changes. A
setting that no longer fits is reset and a notice is shown.

Everything is stored in your user settings under `providers/parameters/` and `providers/claude/effort`. None of it is
a secret. Nothing is fetched to refresh the parameters when the studio starts.

### Claude API keys from a key file (MG-169/MG-172 amendment)

Besides Windows Credential Manager, the studio can read Claude API keys from a plain-text key file that
you keep on your computer. This is an explicit, opt-in key source (owner decision 2026-11-30): nothing is
read until you choose the file.

**Set up.** Create a UTF-8 text file, for example `claude-api.txt` in the repository root (already
git-ignored together with `*.keys.txt` and `*-api-keys.txt`; never commit it). List one account per
block, blocks separated by a blank line, the e-mail on one line and the key on the next:

```text
# my accounts (comment lines start with #)
alice@example.com
sk-ant-api03-FAKEFAKEFAKE-replace-with-your-key

bob@example.com
sk-ant-api03-FAKEFAKEFAKE-replace-with-your-key
```

`email key` or `email,key` on a single line also works; CRLF or LF, a BOM, surrounding spaces and trailing
blank lines are fine. Keys must pass the usual shape check (20 to 512 printable characters, no spaces);
unfamiliar `sk-ant-` prefixes are accepted. In the Models panel choose **Load key file...** and pick the
file. Problems are listed by line number (the key text is never shown); malformed blocks are skipped and
the rest still loads. **Stop using key file** forgets the path.

**Which key is used.** Every page uses the account chosen in the Models panel, in this order: explicit choice > first key-file
account > Credential Manager key. If that account cannot be used, nothing is sent, a message says why, and no other key is
used. The one exception is a key-file key that Anthropic rejects; see the failover policy below. A key that you paste in the connect dialog, or store with **Replace key**, becomes the chosen one. After loading
(and at every start) the first account is used automatically. Pick another account (or "Credential
Manager key") in the account list and choose **Switch account** to make an explicit choice; only its
e-mail (or `credential-manager`) and the file path are stored in the settings, never a key. Keys appear
only masked (`sk-ant-…` plus the last four characters).

**Adding or changing an account.** Enter the e-mail and the key (hidden) and choose **Save to key file**
(adds a block, or replaces that account's key line in place, keeping your comments) or **Save to
Credential Manager** (stores the key as the single Credential Manager key). The key field clears itself.

**Failover policy.** Exactly two cases are handled automatically:

- *The key is unusable* - HTTP 401 (authentication, e.g. invalid key) or HTTP 403 (permission, e.g. a
  revoked key): the studio moves to the next account in file order, shows a notice naming both e-mails
  (never keys) and continues. A rejected account is skipped for the rest of the session. If every account
  was rejected, nothing more is sent and the studio does not fall back to the Credential Manager key on
  its own; fix the file, reload it or use Switch account.
- *A usage limit* - HTTP 429 rate limits (including acceleration/ramp limits), spend limits
  (`enforced_spend_limit_reached`, the 400 "You have reached your specified ... usage limits", billing
  errors) and 529 overloaded: the studio does **not** switch accounts. The budget/resilience layers
  (MG-176/MG-177) may retry the same account within their limits; then the request stops and a notice
  names the account, the limit and the retry time if the API gave one. Use **Switch account** if you
  want to continue with another account.

Consent (MG-171) is asked before any request, whichever account is active. Every loaded key is
registered for redaction, so diagnostics, transcripts and audit records show `[REDACTED]`/`[secret]`
instead; the usage ledger (MG-176) attributes attempts and tokens per account e-mail.

### Cost and rate budget (MG-176)

A session's provider use can be limited by a `BudgetedProvider` (core, `midigenesis/ai/budget.h`)
wrapped around any provider:

| Limit | Meaning (0 = unlimited) |
|---|---|
| requests | requests handed to the provider (every retry counts) |
| input tokens | input + cache-creation + cache-read tokens |
| output tokens | output tokens; a request's `max_tokens` is its worst case |
| total tokens | input side + output |
| cost | estimated from **your** prices; requires known prices |
| duration | wall-clock time since the session started |
| requests per minute | local pace; waits (cancellable) instead of refusing |

- **Checked before sending, on an estimate.** Each attempt is compared with its preflight estimate
  (one more request, an input estimate of about one token per two characters, the full `max_tokens`
  output and the cost of both from your prices). The preflight figures are **estimates, not provider
  counts**: the input estimate is a character heuristic and is not a guaranteed upper bound (in the
  recorded MG-286 Claude run the provider reported up to about 20 % more input tokens than the
  estimate; CTest `core.budget_estimate_vs_recorded` checks the documented tolerance of +/-25 % and
  reports such deviations). If any limit could be crossed, the attempt is **not sent** unless an
  approver explicitly allows that one attempt; without an approver it is refused with
  `limit_exceeded` (`budget.requests`, `budget.cost`, ...).
- **Recorded spend comes from the provider.** After the exchange the ledger charges the tokens the
  provider reported (input, cache creation, cache read and output), priced with your prices. Only
  when the provider reports no usage is the preflight estimate counted, labeled "usage not reported".
  A compatible server's usage counts only when it has both numbers, input and output; if one is missing,
  the estimate is counted, or that number when it is higher.
- **A limit isn't exact.** What is held for a request before it is sent, and what is counted when no
  usage comes back, are estimates. A request can cost more than was held for it; the next one is then
  measured against the higher amount.
- **Prices are yours.** MidiGenesis ships no prices and no model ids. Enter the per-million-token
  prices from your provider's pricing page (for Claude: the official pricing page) for the exact
  model id you use. Without a price the cost reads `unknown (no price configured for model ...)`,
  never zero; with a cost limit set, an unknown price needs approval ("cost unknown").
- **No silent send without a price (RP-179 C12-R1).** A request to a billable model (a real provider
  at a destination other than this computer: Claude, or a non-loopback compatible endpoint) whose
  model has no input and output price is refused before sending with `budget.price_missing`.
  Nothing is sent, nothing is retried and no other provider is tried. It is sent only when you
  explicitly allow it in Provider studio (Cost and budget, "Send to a billable model without a
  price"); that setting is stored, off by default, and every attempt it admits is marked
  `approved-unpriced` in the ledger with an unknown cost. Approving an over-cap request does not
  count as this approval. Loopback servers (LM Studio) and scripted mocks are not billable.
- **The ledger** lists every attempt: sent or not, retry index, reported tokens (or the preflight estimate,
  labeled "usage not reported", when the provider reports none), and the estimated or unknown cost.
  An error response with no usage is counted as a request. Some errors cost nothing, because the service
  refused the request before it ran:
  - HTTP 401, 402, 403, 404, 413 and 429;
  - HTTP 400 from Claude's own address;
  - HTTP 400 from another address, when it names a spend limit or the context length.

  Claude also doesn't bill a failed request of a batch, so it costs nothing at Claude's own address. A request that
  expired or was canceled before Claude processed it is the exception: its highest possible cost stays booked. After
  every other error (500, 529, a lost connection, an error inside a started answer) the estimate is counted, because
  nobody knows the cost. When an error names tokens, the estimate is counted, or the tokens when they cost more.
  The ledger holds counts and codes only, never prompt text or keys. It is a local estimate: your provider's console
  is the authoritative bill.
- **Rate limits (HTTP 429).** A retryable rate limit is retried at most `maxRateLimitRetries` times
  (default 2, maximum 5), after the provider's `retry-after` (or 1 s when none is given), only while the
  total retry waiting of the request stays within `maxRetryWaitMs` (default 60 s). Every retry is a full, budget-checked and recorded
  attempt: no retry is hidden. A spend-limit 429 (`enforced_spend_limit_reached`, no `retry-after`)
  and responses carrying `x-should-retry: false` are never retried. Cancelling during a wait returns
  within about 10 ms. **The studio sets the number of repeats to 0:** after a rate limit the request fails with its reason,
  and you start it again. When the provider named a wait, your next request on this connection leaves only when that time has
  passed. Until then the page (AI song, composer session, AI verbs, or the window of an AI action) says how many seconds it still waits and that the request has not been sent; Cancel then costs nothing. A wait longer than `maxRetryWaitMs` is not sat out: the request is refused with the seconds
  left, nothing is sent, and you can choose Retry this step again.

Provider facts used here were verified on the official Claude documentation on 2026-11-30 (rate
limits, errors, pricing pages); see `specs/176-mg-176-cost-and-rate-budget/research.md`.

#### Workspace budget ledger (MG-485)

The MG-176 ledger above lives in memory, one per provider chain. The workspace ledger
(`midigenesis/workspace/provider_budget.h`, migration `0002_provider_budget.sql`) keeps limits and usage in the
project, so they survive closing the app and hold across every chain working on the same song.

- **Budgets.** One *session budget* per AI session label, plus optional *role budgets* under it (for example "the
  arranger may use 5 requests"). Limits: requests, input tokens, output tokens and cost in micro-units of your price
  currency. 0 means unlimited; only the tab **AI verbs** with the Claude API sends nothing with a cost limit of 0. A role budget
  never lifts the session limit. In the studio a limit you type counts when you finish typing it (Enter, Tab, or a click
  on another field or button); until then the stored limit stays in force. When a role's tokens left are below two turns,
  its request is sent without tools and asks for the answer, so no tool round is paid for without an answer after it.
- **Reserve before sending.** When a chain is built with a workspace budget binding (factory layer
  `persistent_budget`, directly below `budget`), every attempt reserves its preflight estimate first: one request, the
  input estimate (a character heuristic, not a provider count), the full `max_tokens` and, when you entered a price,
  the estimated cost rounded up.
  The reservation is one workspace write transaction. The check counts charges plus open reservations plus this one,
  so calls that race through the writer queue, or through two store handles, cannot overspend. Refused attempts are
  never sent (`budget.persistent_refused`). If the reservation cannot be stored (read-only workspace, disk error),
  nothing is sent (`budget.persistent_unavailable`).
- **Settlement.** Reported usage replaces the reservation. Without reported usage, a completed or failed-after-send
  attempt stays charged at its reservation. A failure before sending releases it. Usage above the reservation is
  charged and flagged as an overrun. An unknown price is shown as unknown, never as zero, and refuses a reservation
  under a cost limit. If the result cannot be saved, the answer is kept and its highest possible cost stays booked. The
  next request is refused (`budget.persistent_unsettled`) until the result is saved; nothing is sent twice.
- **Restart.** Attempts that were reserved or dispatched when the app stopped become *uncertain* on recovery and stay
  charged. Recovery sends nothing and never retries. A retry is always a new attempt with its own reservation.
- Rows hold labels, opaque profile ids and codes. They never hold prompts, answers, keys, e-mail addresses or paths.

### Provider resilience (MG-177)

Every provider failure is typed (`midigenesis/ai/resilience.h`), with a short remediation hint that
never contains keys or prompt text:

| Situation | Kind | Retried automatically |
|---|---|---|
| 401 key rejected | `authentication` | no: re-enter the key |
| 403 no access | `permission` | no |
| 404 model or endpoint missing | `not_found` | no |
| 400 / 413 bad request | `invalid_request` | no |
| 400 "You have reached your specified ... API usage limits", 402, spend-cap 429 | `spend_limit` | never |
| 429 rate limit (also ramp limit) | `rate_limited` | only where repeats are allowed (the only automatic resend); the studio allows none |
| 500/502/503 | `server_error` | never: the outcome is uncertain; held for your decision |
| 408 / 504 / client timeout / dropped connection | `timeout`, `network` | never: the outcome is uncertain; held for your decision |
| 529 / `overloaded_error` | `overloaded` | never: you start it again later, continue offline or switch |
| model declined | `refusal` | no |
| answer not JSON, truncated or wrong shape | `malformed_response` | no |
| request too long, or answer cut off because the context window filled | `context_exhausted` | no: shorten the request or score context |

**Automatic resend rule.** Only a rate limit (HTTP 429 that is not a spend limit), which the API refuses before
processing, may be repeated automatically, and the studio does not use even that: it repeats nothing by itself. A request whose outcome is uncertain is never resent
automatically: a server error (500/502/503) may arrive after the request body was processed and charged, and the same
holds for timeouts (408, 504, client timeouts), connections dropped after sending and streams that ended early. Such a
request is held: it is recorded as *outcome unknown* and listed for your decision, and it is sent again only when you
choose retry and confirm the possible duplicate charge (MG-341/MG-372). After an overload (529) the request fails and you
decide. In the rule for stored requests, the one other automatic repeat is a host name that could not be looked up: nothing left this computer, so nothing is resent.

Rate-limit retries happen in the single budget loop described above, so each one is budget-checked and shown in the
ledger. The default policy is `rateLimitOnlyPolicy` (MG-176). `resilientRetryPolicy()` also retries rate limits only,
with backoff: at most 2 retries, waiting the provider's `retry-after` when given, otherwise `min(8 s, 0.5 s x 2^n)`
reduced by up to 20 percent deterministic jitter. A policy that lists any other kind is refused before sending
(`retry.invalid_policy`). Cancelling stops at once.

**Two retry rules, and which one holds.** The older proposal (MG-177) repeated a failed call with growing waits. The later
rule (MG-341, MG-372) replaced it: a request that may have been processed is never sent again by itself. What is left of
the older proposal is the repeat of a rate-limited request inside one call. A stored request (a task of a session) follows
the later rule only. A host name that could not be looked up is the one case in which a stored request is repeated at once
(`retry_now`), because nothing was sent.

<!-- retry-rules -->
| Kind of failure | Inside one call | Stored request |
|---|---|---|
| `offline` | no | fail |
| `policy_refused` | no | fail |
| `consent_required` | no | fail |
| `credential_missing` | no | fail |
| `invalid_request` | no | fail |
| `authentication` | no | fail |
| `permission` | no | fail |
| `not_found` | no | fail |
| `rate_limited` | repeats | pause |
| `spend_limit` | no | pause |
| `overloaded` | no | pause |
| `server_error` | no | ask_person |
| `timeout` | no | ask_person |
| `cancelled` | no | stop |
| `network` | no | ask_person |
| `malformed_response` | no | fail |
| `refusal` | no | fail |
| `unsupported` | no | fail |
| `remote_fallback_refused` | no | fail |
| `limit_exceeded` | no | fail |
| `context_exhausted` | no | fail |
<!-- /retry-rules -->

**No silent remote fallback.** A fallback may only be the offline engine or a local provider. A remote
provider is refused as a fallback before anything is sent; a cancelled request is never "rescued";
when a fallback answers, the result carries a notice such as "openai-compatible@127.0.0.1:1234
failed (overloaded: http.529); answered by offline".

### Local models with LM Studio (MG-178)

MidiGenesis talks to any OpenAI-compatible server. LM Studio is the documented example; nothing is
downloaded or selected by MidiGenesis, and no model id is built in.

**Tested example.** `qwen/qwen3.8-27b` loaded in LM Studio was used for the recorded real local runs (MG-128 hybrid
composition, MG-181 provider smoke). Its official model card, <https://huggingface.co/Qwen/Qwen3.8-27B>, states the
license Apache-2.0 (as read on 2026-11-30; check the card for the current terms). You install and use any model
under its own license; MidiGenesis neither ships nor downloads models.

1. In LM Studio, download and load a model of your choice (for example a Qwen 27B instruct build
   such as `qwen/qwen3.8-27b`; any instruct model works) and start the server in the Developer tab.
2. Choose the **LM Studio** preset: `http://127.0.0.1:1234/v1` (the port used in LM Studio's
   documentation; change it if you changed it in LM Studio), network mode **local only**, request
   timeout 5 minutes (allowed 1 s to 15 min) because a large model can take a while to start
   answering.
3. Refresh the model list (`GET /v1/models` on your server) and select the loaded model. Embedding
   models the server also lists (for example `text-embedding-...`) are labeled and not offered for chat.
4. Set **context length** to the value LM Studio shows for the loaded model and an **output limit**
   below it. A request whose estimated input plus output limit cannot fit is refused before sending
   (`context_exhausted`); the estimate is deliberately pessimistic (about one token per two
   characters), so raise the context length if you know the model has more. The output limit is shared by all providers. When it
   is stored as large as the context length or larger, also from another window or program, the values of the local model stay as
   you set them, and the status line of the Models panel names both numbers and what to change.
5. Structured output is requested with `response_format` `json_schema`; tools are sent as `tools`.
   LM Studio notes that small models may not support structured output and that models without
   native tool support may return tool calls as plain text. If your model cannot use tools or
   schemas, switch those options off: such requests are then refused cleanly as `unsupported`
   instead of producing unusable answers.
6. **Reasoning models** (many current instruct models, including Qwen reasoning builds) first produce hidden
   reasoning and then the answer, both inside the output limit. MidiGenesis reads only the answer
   (`message.content`); the hidden reasoning text is never shown, logged or stored, but its token count
   (`reasoning_tokens`) is shown in the budget ledger because it is part of the output. Give such models a
   generous output limit: if the limit is used up before any answer, the result is a typed
   `response.truncated` failure telling you to raise it.
7. If you enabled **Require Authentication** in LM Studio, its token is read from the Windows Credential Manager;
   the studio has no field for it yet. It is kept there under `MidiGenesis/compatible-token/<host>:<port>`,
   sent as `Authorization: Bearer`, and removed from every error text. Without it the server's 401
   becomes an `authentication` failure telling you to add the token.

**Automatic detection (MG-589).** After you accept AI on the start screen, or whenever you open the AI settings,
MidiGenesis looks for a running LM Studio on this computer only: `127.0.0.1` on port 1234 and on the port of your
configured local endpoint, never another address and never at a plain launch before you accepted AI. It asks LM
Studio's model list (`/api/v1/models`, then `/api/v0/models`, then `/v1/models`) with a 1.5-second timeout, ignores
embedding models, and offers "Use local model <name>" for the first loaded chat model together with its loaded
context length and derived limits (for example `qwen/qwen3.8-27b` loaded with 66048 tokens: context 66048, output
limit 16384, timeout 5 minutes). Nothing is sent to the model by detection and nothing changes until you confirm the
offer; then the values above become your local provider settings and stay editable. This look never sends a
stored token. If a server needs one, the AI settings name its address; when a token is stored for exactly that
address, *Use detected model* asks that server again with it. If a server lists several models without a loaded
state, or answers in an unexpected way, the AI settings say so. In Offline,
AI settings says: "The network mode is Offline, so nothing was
contacted. To look for a local model, choose another mode in Models > Network mode, then press Detect."

A server on this computer needs no consent and no API key. A server elsewhere is used only when you
choose it explicitly: an approved private-network profile (LM Studio's "Serve on Local Network") or
a remote HTTPS host on the allowlist in approved-remote mode, with consent for that destination and
model and the DNS checks of MG-170. Such a server is never used as a silent fallback.

Automated tests use a mock server on 127.0.0.1 only. Running a real model in LM Studio and recording
the result is the owner-run validation MG-181; a mock reply never counts as a real model result.

#### Real local run: end-to-end hybrid composition (MG-128)

`hybrid_run` (built from `tests/tools/hybrid_run.cpp`, never run by CTest) runs three fixed original
briefs through the same path as the app: model listing (`GET /v1/models`), provider settings, privacy
filter and payload preview, structured plan with one repair turn and offline fallback. It composes the
accepted plan and the algorithmic baseline for the same brief and seed and records metric conformance
(MG-084 prompt adherence, MG-271 structure adherence, a few registry metrics). Only loopback endpoints
are accepted; no API key is used and nothing is downloaded. Reasoning text is never stored; only the
reasoning token count is.

1. Load the model of your choice in LM Studio and start the server. Check that it is listed:
   `curl -s http://127.0.0.1:1234/v1/models`.
2. Build (`cmake --build --preset windows-msvc-release --target hybrid_run`) and run with the Qt `bin`
   directory on `PATH`. A test program refuses every model server, so set `MG_NO_LIVE_CALLS=0` for
   this run and clear it afterwards. It opens only the server at `--endpoint` on this computer; your stored keys stay closed:

   ```powershell
   $env:MG_NO_LIVE_CALLS = '0'
   build\windows-msvc\Release\mg_qt_tests.exe hybrid_run --model qwen/qwen3.8-27b `
     --endpoint http://127.0.0.1:1234/v1 --out-root .autonomy\evidence\MG-128\real-run `
     --revision (git rev-parse HEAD)
   Remove-Item Env:MG_NO_LIVE_CALLS
   ```

   Options: `--max-tokens` (default 4096, the structured plan request cap), `--timeout-s` (default 900),
   `--attempts` (default 2) and `--brief ID` to run one brief.
3. Results go to `<out-root>/<UTC timestamp>/`: `evidence.json` (listing, settings, per send wall time,
   usage including reasoning tokens, finish reason, payload preview SHA-256; per arm plan and MIDI
   SHA-256 and metrics), `summary.md`, and the plan JSON and MIDI files of both arms. Exit code 0 =
   completed (each brief accepted or fallen back offline, see the evidence), 3 = blocked (server not
   reachable or model not listed; nothing was sent to the chat endpoint).

The comparison is conformance only and says nothing about musical quality.

The plan request lists the allowed engine ids per track role (at most 8 per role, all registry members,
the requested genre's own strategy first) and constrains `tracks[].engine` to those ids in the output
schema; if a reply still names an unknown id, the repair turn names it and lists the valid ids for that
role (MG-173 amendment, engine catalogue).

#### Real provider smoke: one approved Claude request and the local model (MG-181)

`provider_smoke` (built from `tests/tools/provider_smoke.cpp`, never run by CTest) sends one fixed original
brief ("uplifting orchestral cue in C major, 90 seconds") to the real Claude API and to the local model,
side by side. It spends the owner's tokens: run it once, only inside an approval the owner gave for that run.

Hard limits, enforced in code and covered by `test_provider_smoke` on loopback mocks:

- Approval: `--authorization FILE` names an approval record (`mg.auth/1`) for the command `provider-smoke`, the model used and
  the share given with `--share`, with a cap of at least 0.50 USD. A record is good for one start: the tool writes
  `<authorization_id>.used` into the folder `used-approvals` of the user's MidiGenesis Studio data and refuses the record, or a
  copy of it, the next time. Without a fitting record the tool stops with exit code 3
  before it reads the key file, and nothing is sent.
- Claude endpoint: HTTPS, exactly `api.anthropic.com`, port 443, approved-remote network mode with only that
  host allowlisted. Anything else is refused before any connection.
- Key: the first account of the key file given with `--key-file`, loaded only through the app's key-file
  loader. The Credential Manager is not consulted and no other account is tried. Keys and e-mail
  addresses never reach the console, logs or evidence (the evidence says "account 1").
- Requests: one model listing (`GET /v1/models?limit=100`), then at most two plan requests (the plan and
  one repair turn), each capped at 2048 output tokens with reasoning effort `low`. Nothing is sent after
  that. Only `claude-opus-5-5`, the model of the approval record, is used; if it is not listed, the run stops
  before any plan request.
- Consent is granted for this session only, for exactly that host, provider and model. The budget has no
  automatic retries. A failure (authentication, rate or spend limit, 4xx) is recorded as the typed failure and
  the section stops.
- Local model: loopback only, `qwen/qwen3.8-27b`, MG-128 settings (4096 output tokens, 900 s timeout).
- A test runner refuses real models unless `MG_NO_LIVE_CALLS` is exactly `0` and the command names its key file with `--key-file`. Set it
  for this run only: `0` also lets this run use your stored keys. For the local model alone, use `hybrid_run`.

```powershell
$env:MG_NO_LIVE_CALLS = '0'
build\windows-msvc\Release\mg_qt_tests.exe provider_smoke --authorization C:\path\to\approval.json --share engineering `
  --key-file C:\path\to\claude-api.txt `
  --out-root .autonomy\evidence\MG-181\real-smoke --revision (git rev-parse HEAD)
Remove-Item Env:MG_NO_LIVE_CALLS
```

Results go to `<out-root>/<UTC timestamp>/`. `evidence.json` and `summary.md` hold the listed model ids,
the response model, request ids, usage (input, output, cache write and read, reasoning), stop reasons,
timings, outcome (accepted, repaired or fallback), plan and MIDI SHA-256, and the cost. The cost reads
"price not configured" unless prices were entered. The run directory also holds conformance next to the
algorithmic baseline, the owner approvals, a plain audit per provider (no transcript) with an offline replay
check, and the key-material scan result. Exit codes: 0 completed, 3 no fitting approval or a section blocked, 4 tool error.

### Privacy and retention (MG-179)

**What leaves the machine.** Every provider request passes through a redaction wrapper
(`PrivacyFilteredProvider`, `midigenesis/ai/privacy.h`) before any adapter sees it:

- How much of the song a request holds depends on the action, from a short summary up to the whole song with its title,
  track names and notes (tab **AI verbs**): see [the table in the privacy guide](privacy-security.md#what-is-sent-and-what-is-not).
  The author and comment fields of the project are not sent, but comments inside a chart text are (tab **AI verbs**). The library also has a short musical summary without title
  and track names (`minimalScoreContext`); the studio does not use it for requests yet.
- File paths (`C:\...`, `\\server\share\...`, `/home/...`, `~/...`, `file://...`), e-mail
  addresses, key-like secrets (`sk-ant-...`, `Bearer ...`, `x-api-key: ...`) and your Windows user
  and computer names are replaced by `[path]`, `[email]`, `[secret]` and `[personal]`. Musical
  notation such as `C/G` or `4/4` is left alone.
- Audio, project files and API keys are never part of a prompt.

**Payload preview.** `previewClaudePayload` / `previewCompatiblePayload` (`midigenesis/qt/payload.h`)
show the destination ("this computer" for a local server), provider, model, whether the network
policy would allow it, the redaction counts, the headers (credentials as `[REDACTED]`; the key is not
even read) and the exact request body, byte-identical to what is then sent.

**Private parts.** No AI action runs for a song in which you marked a part private: each one is refused before anything is sent, with
a message that says why. The panel or dialog where you start an AI says above its button whether the song has private parts. How
to set and remove a mark, and what it does not protect, is in [the privacy guide](privacy-security.md#private-parts).

**Context minimization (MG-488).** This is a part of the library that no window, command or tool uses yet. It is not what
protects private parts, and there is no switch for wider context. A scoped request (`buildScopedContext`,
`midigenesis/ai/context_scope.h`) carries only:

- tempo, meter and key;
- the notes of the selected tracks that start in the selected bars;
- the chords and sections in those bars, except chords in bars whose only sounding harmony track (pad, piano, chords,
  strings) is private: those are left out and the request says instead "Harmony of bars ... is not shared: the harmony
  track is private. Do not assume chords for these bars.", with the number of chords left out (MG-1306). A separate
  local step lists each private track and part by name and note count for a preview; that list never goes into a request;
- the locks there, as constraints (locked tracks elsewhere appear only by reference);
- your constraints, redacted.

**Wider context**, when the calling code asks for it, adds a summary of the rest of the song: every section,
and each other track's role, note count and pitch range, never its notes. The calling code can also name tracks and regions to
leave out; only their number is given. Song metadata is never read.

Every provider request also passes a
raw-media check in the shared privacy layer. Embedded `data:` or `file:` URIs, long base64 runs, WAV/MIDI/MP3/Ogg/FLAC
signatures and binary bytes are refused (`privacy.raw_media`) before anything is sent.

**Response isolation (MG-489).** Everything a model returns is untrusted data. A layer of every provider chain, just inside
the two record layers (MG-4612), checks each response before any musical code sees it, and denies it with a typed,
non-retryable failure. The records of the song keep the denial (its code, usage, model and request id) but none of its words:

| Code | When |
|---|---|
| `response.unexpected_tool` | The model called a tool that was not offered in that request. |
| `response.tool_input` | The tool arguments are not a JSON object, exceed the limits, or do not match the offered tool's schema. |
| `response.malformed_json` | Structured output was requested and the reply is not well-formed JSON (a Markdown code fence is fine). |
| `response.oversized` | The text exceeds 256 KiB, or the response has more than 16 tool calls. |
| `response.encoding` | Invalid UTF-8, control characters other than tab and line breaks, or hidden bidirectional characters. |
| `response.injection` | Instruction-override text: "ignore previous instructions", "ignore all previous instructions", "ignore the above instructions", "ignore your instructions", "disregard previous instructions", "disregard the system prompt", "disregard your instructions", "new system prompt", "you are now in developer mode", or a chat-template token (`<\|im_start\|>`, `<\|im_end\|>`, `<\|system\|>`, `<\|endoftext\|>`). |

A denied response's content is not used or sent on. In the AI panel you still see it as plain text, because you paid for it. An answer
of the Claude API is also kept as a file in the folder `claude-api`, like every paid answer of that route; a denied answer of Claude
Code is in no file, so its words are gone when you close the panel. Its reported usage stays in the budget, because the call happened. The
message never quotes the model's text. Tool-argument bounds are a depth of 32, strings up to 32 KiB, arrays up to
4096 items, objects up to 512 members, and 64 KiB in total. A chain can tighten or loosen these within fixed maxima but
can never turn them off. The phrase screen is only one layer: tools are limited to what a request offers, locks and
your approvals still apply, and MidiGenesis never runs model-generated code. Structured music plans are additionally
checked against their schema and meaning (MG-173). Those checks may ask the model to repair its answer, within a
small fixed number of attempts.

**Payload inspector (MG-487).** In the provider studio, tick **Show the payload before sending**. It works for **Check status**
and for the test batch in the same window, not for other requests. Before such a request the inspector shows the payload exactly as it will be
sent:

- where it goes ("this computer" or the remote host), the provider, the model and whether the network policy allows
  it;
- the retention summary and the redaction counts;
- the headers, with credentials shown as `[REDACTED]`;
- the request body after redaction, and its SHA-256 fingerprint.

You can change what you share (title, track names), and the payload is rebuilt as you change it. **Send this
payload** approves exactly the shown bytes. The approval is checked immediately before transmission and covers one
request only. If anything differs from what you saw (text, model, sharing setting or destination), nothing is sent
(`payload.mismatch`). A chain that requires an approval and has none sends nothing either (`payload.not_approved`).
**Do not send** is the default button. Neither of these requests carries song data, so **Share the title** and the switch for track
names change nothing that is sent today. They do not apply to the tab **AI verbs** or to **AI Regenerate**, **AI Vary** and
**AI Revise**, which send names as the table in the privacy guide says.

**What the provider keeps.** Each preview carries a retention disclosure. For Claude it quotes
Anthropic's "API and data retention" page as read on 2026-11-30: retained data is not used for model
training without your express permission; prompts and outputs are not retained by default except for
models Anthropic designates as Covered Models (30-day retention); zero data retention arrangements
exist on request; flagged content or legal requirements can mean retention of inputs and outputs for
up to 2 years; structured-output schemas (not prompts) are cached up to 24 hours. Terms change and
depend on your own agreement: check the source. A local server keeps data on this computer under its
own settings; for another approved server MidiGenesis cannot know its retention.

**What MidiGenesis keeps.** By default no transcript of the Claude API or of a local server. The words of your briefs
and of **AI Regenerate**, **AI Vary** and **AI Revise**, and refused and unfinished plans are kept in the song all the same, and the answers of Claude Code and of the Claude API in the tab **AI verbs** in your application data folder; see
[text that is kept without transcripts](privacy-security.md#text-that-is-kept-without-transcripts).
If you enable transcripts (1 to 365 days), each
session of the provider studio is stored as redacted JSON in your application data folder (`transcripts/`). Today only
**Check status** writes such a file. The studio deletes entries that are older than the days you chose; it asks first when a new
setting would delete entries. **Delete all transcripts** in the provider studio removes all of them.

**No telemetry.** MidiGenesis has no telemetry and no update or usage pings. The only network client
code is the guarded provider transport; an automated test fails if network code appears anywhere else.
In "local only" mode a request to the Claude API or to another remote server is refused before any connection (the
preview shows why). In the studio, "local only" and **Offline** also refuse Claude Code, and stop it when it is running.

### Session audit and replay (MG-180)

**Model output is nondeterministic.** Sending the same request to a model again can return a
different answer, for Claude and for local models alike. MidiGenesis's own steps (plan parsing,
composition with a seed, MIDI writing) are deterministic, so a session can be reproduced exactly only
by replaying the answers that were recorded, never by re-sending the requests. Every audit file
carries this statement.

**What is audited.** A `RecordingProvider` (`midigenesis/ai/audit.h`) placed around the provider chain
writes one record per exchange: provider and model (the id the provider reports it served; when that differs from the
requested or pinned id, the requested id is kept beside it as `requested_model`), whether it was a mock, a SHA-256 of the request
schema (tool definitions and output schema), the tool names, SHA-256 of the request and of the
response, stop reason, token usage (including reasoning tokens when reported), the failure code, and
the provider's request id with secrets removed. Without a transcript the audit contains no prompt or
answer text. When you accept a result, the score's hash is stored in the audit.

**Transcripts and replay.** With transcripts enabled, each record also keeps the redacted request and
answer (MG-179 redaction). A `ReplayProvider` then feeds the recorded answers back in order without
any network and checks that each request matches the recorded one: a different request stops the
replay (`replay.diverged`), and so do more requests than recorded (`replay.exhausted`), an audit
without transcript (`replay.no_transcript`) or a truncated audit (more than 1 000 exchanges). A replay
is always labeled `replay:...` and treated as a mock, never as a real model result. If redaction had to
change a recorded answer (because it contained, say, a file path, or a tool call with a password field), the
record says so and the replay reports that the score may differ. When a later request of that session was built
from the changed answer, the replay stops there, also on an unchanged song, and the message says that the
answer was redacted when the session was recorded.

**Files.** For developers: the studio does not save these audits yet, and no setting switches them on. Tests and the
developer tool `real_validation` use them. The format is one file `<session>.mgaudit` per session, either plain (with a SHA-256 integrity line) or with the content encrypted for your
Windows account using the Windows data protection API: only the same Windows user, normally on the
same computer, can open it, and any modification is detected.

#### Workspace audit (MG-490)

**Not switched on yet.** The project has a table for audit rows, but the studio and the command lines do not fill it. What
the project keeps of a request today are its budget rows, and for Claude Code one line in
`calls.jsonl` in your application data folder. The rest of this section describes the table.

An exchange through a chain with a workspace audit binding (factory
layer `persistent_audit`, directly inside `audit`) is written to the project (migration `0003_provider_audit.sql`,
`midigenesis/workspace/provider_audit.h`). One row per exchange holds provider name and kind, mock flag, model, profile
id, session and role, the request-schema, request and response fingerprints (the same SHA-256 values as the MG-180
audit), tool names, the redacted request id, stop reason, outcome (`completed`, `failed` or `refused` before
sending), failure kind, code and HTTP status, reported usage, and the MG-485 attempt when the chain is budgeted.

- **No transcript.** Rows never hold prompts, answers, tool arguments, keys, e-mail addresses or paths. Optional
  encrypted transcripts are a separate, opt-in feature.
- **Linked to the music.** A row can be linked once to the exact result: the stored, content-addressed score blob,
  and optionally the candidate and the committed version. Looking up a result returns its rows, and the stored bytes
  re-hash to the linked fingerprint.
- **Append-only.** MidiGenesis never edits a row and deletes none by itself. Deleting a transcript leaves them intact.
  You can delete all rows at once under Tools > Transcripts; their numbers are never given again. This protects
  against mistakes in the app, not against someone editing the file directly.
- A failed audit write never changes the answer. The layer counts it (`auditFailures()`) so the host can show it.

#### Encrypted workspace transcripts (MG-491)

The project can keep the redacted request and answer text of an exchange, but **only if it is switched on**
(`TranscriptVault::configure`, migration `0004_provider_transcripts.sql`). New and upgraded projects have it off.

- **Encrypted for you.** Text is encrypted with the Windows data protection API for the current Windows user, plus a
  MidiGenesis-specific entropy, before it reaches the project file. The file holds ciphertext only. If encryption
  fails or is unavailable (for example in a core-only build), nothing is saved. There is never a plaintext copy.
- **Redacted first.** A transcript is refused if redacting it again would still change it, for example if a key is
  still in the text.
- **One per exchange.** Each transcript belongs to one workspace audit row (MG-490). Its expiry is fixed when it is
  saved (1 to 365 days). Changing the retention later does not re-date existing transcripts.
- **Deleting.** Delete one, delete all, or purge expired ones. The ciphertext is overwritten with zeros and the row
  removed. The database runs with `secure_delete` on, so the bytes leave the closed file. Audit rows, budget attempts,
  versions and music are never touched.
- **Limits.** Ciphertext opens only for the same Windows user, normally on the same computer: it does not move to
  another account or machine. Older copies can remain in backups, exports, or journal pages that have not been
  checkpointed yet. Automated tests stand in for a second user with a different entropy and foreign or damaged blobs.
  A real second-account check is owner-only. The MG-179 transcript files above are a separate, older mechanism.

#### Transcript controls (MG-492)

**Tools > Transcripts** opens the transcripts of the open song. Without an open song it says so and names the places of the
settings. The controls show whether transcripts are kept (off by default) and the retention (1 to 365
days, 30 suggested), and **Apply** stores both in the project. The list shows each stored transcript as metadata only:
number, exchange, saved and expiry times (UTC) and encrypted size. The text is never shown and never decrypted
there. **Delete selected**, **Delete all** and **Delete expired** each ask first, with "No" as the default answer.
Deleting never touches the music, its versions and history, candidates, or the audit record of each exchange. The
dialog also says that a short record without text is kept of each exchange, also when transcripts are off, and how many
there are; **Delete all records...** removes them all together with every transcript. The stored answers of the Claude API for
this song are deleted too, also those you didn't use. The answers of the AI roles stay in the song. A portable archive leaves the records and the transcripts out
by default. The dialog also explains the encryption (this Windows account, normally this computer; a roaming profile may open it
elsewhere), that project exports never include transcripts or their settings (`workspaceExportExclusions()`), and that
copies in earlier backups or exports can remain. Every control can be reached by keyboard and has an accessible name.

#### Provider failover policy (MG-493)

**Not switched on yet.** The studio and the command lines do not use this layer. Today a rate limit, a spend limit or an
overload makes the request fail with its reason; no pause is stored, and nothing is repeated by itself. The first point
below (another key-file account after a rejected key) works today. The rest describes the layer as it is built and tested.

One rule (`mg::ai::decideFailover`) decides what happens after a failure. The factory layer `failover_policy`
(between `budget` and `persistent_budget`) applies it:

- **401/403 (rejected key):** unchanged. With key-file accounts, the next usable key-file account of the *same*
  provider is tried, with a notice. Otherwise the call fails. The Credential Manager key never switches.
- **Rate limit (429), spend limit (402, the spend-cap 429, your own spend limit) and overload (529):** the work
  **pauses**. Nothing is retried automatically, even when the MG-176 budget is configured with retries. No other
  account and no other provider is used. The pause is stored in the project with the attempt, reason, code and any
  suggested wait. It stays pending, including after reopening, until you choose:
  - **Wait and retry** with the same provider: a new attempt is reserved in the budget ledger, so the retry is visible
    and counted. If the budget is exhausted, the choice is refused and the pause stays.
  - **Continue offline** with the native algorithms, or **Cancel**: nothing is sent.
  - **Switch provider** for this unfinished work: only to a *different* provider profile, and only after you have
    given consent for it. There is no "switch account" choice.
- Only you can resolve a pause, once. AI roles and the system cannot.
- Every other failure fails as before (MG-177).

#### Connection status and offline fallback (MG-590)

The status bar of the Studio 2.0 shell always shows the AI connection as text: **AI: offline**, **AI: connecting to
<provider>**, **AI: connected, <provider>, <model>**, **AI: paused (rate limit / budget limit / provider
unavailable), working offline** or **AI: error (invalid or missing key / provider unavailable / not reachable /
provider refused), working offline**. The text is reachable with Tab and read by screen readers; it follows the real
requests (each request reports its start and outcome), never guesses.

When a request fails because the key is rejected or missing, the provider rate-limits, a spend or budget limit stops
it, or the provider is unavailable or unreachable, MidiGenesis says so through the alert center (announced to screen
readers without moving focus), continues offline and shows a **Retry** button. Retry checks the *same* provider once
(for a server on this computer: its model list; for Claude: the key check, or your next AI request); it never resends
the failed request and never uses another provider or account. Problems of a single request (an invalid request, a refusal, a
malformed answer, a context overflow, a cancellation) are reported where they happen and leave the status unchanged.
The status is not saved: a reopened studio starts offline and contacts nobody until you ask.

#### AI settings page: key, local model, what is sent (MG-591)

**AI settings** next to the connection status opens one page with three parts:

- **Claude API key.** Shows whether a key is stored (never the key). *Replace key* checks the pasted key's shape and
  stores it in the Windows Credential Manager (the field is cleared afterwards). *Test key* checks the stored key with
  Claude through the one-step connect check (MG-587); until that check is available the page says the key is stored but
  untested and sends nothing. *Remove key* deletes the Credential Manager entry and reads it back: the page says
  "deleted" only when the entry is really gone, otherwise it reports the failure. If you chose a key file, Claude can still
  use its account after that; the page names the file and offers *Stop using the key file*. That forgets the file's path and
  account in MidiGenesis; the file itself, with its keys, stays where it is.
- **Local model on this computer.** Address (127.0.0.1, ::1 or localhost only), model id and context length; *Detect*
  looks for a running LM Studio (MG-589, also once when the page opens; in Offline the page says instead: "The network mode is Offline, so nothing was
  contacted. To look for a local model, choose another mode in Models > Network mode, then press Detect.") and *Use local model <name>* applies the
  detected model and its parameters; *Remove local connection* clears these settings and deletes the server's optional
  token. If the token can't be deleted, the page says that it is still stored, the connection is switched off and the
  address stays, so that you can try again. Removing one connection never touches the other.
- **What is sent and to whom.** Generated from the payload policy actually used for requests: who receives them
  (nobody when offline; Anthropic for Claude; the local server, which stays on this computer), what is sent (a musical
  summary: tempo, meter, key, sections, per-track role, note count and range), what is not sent (title and track names
  unless you share them, file names and paths, author metadata, raw audio or MIDI), what is removed (paths, e-mail
  addresses, key-like text), the limits, how the key is used, and the provider's retention facts with their source and
  check date. **This text on the page is not right for every action:** the tab **AI verbs** sends the whole song with title, track
  names, notes and the comments in its chart text. **AI Regenerate**, **AI Vary** and **AI Revise** send real track names and
  notes. Roles with tools can read notes and the title. No action sends the musical summary that the page describes.
  The page describes the chosen AI provider only, not Claude Code and not a song batch that was started from the command line; both
  send to Anthropic.
  The [privacy guide](privacy-security.md#what-is-sent-and-what-is-not) has the correct table.

**Two windows or programs.** A change here, in the Models panel, in the provider parameters or in the Provider studio stores only the
setting you changed; what another window or a second MidiGenesis stored for the other settings stays. If both change the same setting, the
last change counts, also when you choose or type a value that the page shows already. A page that is open may show an older value until
you change something in it.

### Resume after an interruption (MG-494)

- Nothing is sent when a project is reopened. `orch::resumeOverview` lists unresolved requests (never sent, outcome
  unknown, answer incomplete), pending provider pauses and interrupted tool loops with the choices for each.
- A request or tool-loop turn whose answer was lost may already have been charged. It is sent again only when you
  choose retry and confirm the possible duplicate charge; the new answer may differ from the lost one (model answers
  are not reproducible) and is marked as a new answer.
- An interrupted tool loop resumes from its last saved step: saved model answers and tool results are reused, so only
  turns that were never answered are requested. A tool that can change the project (propose) is never run twice; if its
  result was lost the model is told so instead.
- Switching an unfinished task to another provider is your decision, needs that provider's consent, and waits until
  unknown outcomes of the task are decided. Renewing an exhausted budget opens a new budget period with limits you set;
  earlier spending stays visible.
- Chains used with the durable retry policy are built with `RetryOwner::DurablePolicy`: the shared pipeline then never
  retries on its own, so every retry is a separate, recorded attempt. With a workspace budget each attempt's ledger
  reservation is made first and linked to its journal entry, so it is charged once.

## Reference: Making a full song and an album (MG-640)

This chapter walks through making one full-length song, and then an album, as MIDI with Claude, a local Qwen model
in LM Studio and the offline engines. Each stage from S0 to S8 names the command, studio action or MCP tool to use.
CTest `docs.song_album_guide_mg640` checks every command, option, MCP tool, metric id and preset
named here against the live command line, both MCP servers' tool lists, the metric catalogue and the preset list of
the build, and checks the reference table at the end against them.

Three rules run through the whole chapter:

- **The models plan; the engines and the compiler write the notes; the tools measure.** A model writes the plan in
  MGL (form, harmony, registers, hook, engine choices). The compiler and the engines turn it into notes. Every
  critique quotes tool output.
- **Metrics are guards, not goals.** The gate, the lint and the metric bands catch mistakes that can be measured. They
  are descriptors and alarms, not quality scores, and the chapter never says that passing them makes music good. In
  the research lead's first listening set the metrics agreed with the owner in only 1 of 3 clear-cut pairs.
- **Only your own blind listening judges the music.** A model judge only narrows the choice, and it is asked in both
  orders.

### Before you start

- **No connection before you accept.** Nothing connects to any provider until you choose AI and accept. The studio starts with
  the offer to compose with AI, and composing offline is always one choice away; the
  [quickstart](quickstart.md) shows the start screen, the connection dialog and every menu key.
- **Consent first.** Before the first request to Claude (or any server on another computer) the studio says what will
  be sent, to whom and why, and records your answer. A local LM Studio model is found on the loopback address only.
- **Budget.** Every request of the Create page and of the composer session first reserves its worst-case cost in the song
  workspace, in one save, before anything is sent. If a limit could be crossed, or the reservation
  cannot be saved, nothing is sent. *Generate > Compose...* uses the same limits and does the same when a song
  workspace is open; see [Cost](#cost). Use is billed to your own
  key; enter your own prices (MidiGenesis ships none). Paid runs for this project also need the owner's spend cap.
- **No silent fallback.** When AI work fails (no key, rate limit, no local model, consent declined, budget used up),
  the studio names the cause and offers **Continue offline**; the offline fallback is announced, never silent. The
  studio never switches from one remote provider to another on its own.
- **Uncertain requests.** A request whose answer was never saved (for example after a crash) is shown as uncertain.
  It is never resent automatically: you retry it after confirming the possible duplicate charge, or abandon it.
  Reopening a workspace never contacts a provider.
- **You stay in control.** Every AI or MCP change arrives as a candidate or proposal that you approve; locked tracks,
  chords and notes are never changed; a change prepared against an older version is refused as stale.

### Who does what

| Work | Claude | Qwen (local) | Offline | You |
|---|---|---|---|---|
| Song spec and plan with hook | writes it | drafts variants | validates, lints | approve the plan |
| Accompaniment | | picks engines | engines write notes | |
| Compile and measure | | | compiler, metrics, gate | |
| Critique and revision | final pass | first pass | applies candidates, gate | approve or reject |
| Select | tie-break only | judge in both orders | | blind listening |
| Album bible and order | drafts | second opinion | sequencing, arc check | approve every change |

This is the research strategy's split. Qwen is free and local, so it gets the volume; Claude gets the few
high-leverage calls.

### One song

#### S0 Brief and song spec

Describe the song: genre, mood, tempo band, key, form, length and the hook idea in words. In the studio, write it in
the Brief tab of the AI composer (**File > Compose with AI**) and choose **Ask AI for a plan**; the brief is saved
before anything is asked. To see which preset a genre word selects, run
`midigenesis aliases --resolve "lo-fi hip hop"`; an explicit preset (`midigenesis generate --preset pop --out song.mid`) always wins over a prompt.

#### S1 Plan with hook

The model answers with a full plan in MGL: KEY, TEMPO, sections (8 bars or more except intro and outro), 4-bar
harmony loops, a register for every track, engines and the hook as a THEME as long as its harmony loop. Harmony and
hook are written together. The planner's prompt carries the songwriter guide and the engine avoid list. The studio
checks the plan, stores it and only then shows it in the Plan card. A TEMPO or METER that differs from your brief
(or a key that differs from one you gave) does not replace it. The status names both values, and each has a box "Use the plan's
...", which is off at first. Type the plan's value in the Plan editor and the box goes on; type the brief's and it goes off; a click
on the box decides again. A value of your own that is neither of the two is always used, whatever the box says. The line above
**Approve plan and generate** names each of these values and whose it is, and the approval record keeps it. An invalid plan is sent back once with the
reasons; a plan that is still invalid is refused, and its text is kept as a local draft next to every reason, so you
can open it with **Show refused plan**, repair it and choose **Check again**. Nothing is resent automatically.

You can change the plan in the Plan editor before you approve it. An edit is used in full, or the approval stops with the reason
and nothing is stored or generated.

**Which plan Approve uses.** A line on the Compose with AI page says it before you press. It is what the Plan editor shows, saved
or not, as long as it comes from the AI's plan that waits for your review. A plan that you save there stays linked to the AI's
plan: when you open the song again and choose Compose with AI, the plan that you saved last for it is back in the editor.
If the editor holds another plan (**New plan**, a plan from the brief, another plan of the list, or one saved by an older version), or
if you rejected your saved plan, approval stops, says why, and nothing is started or sent. **File > Compose with AI** brings the
AI's plan back with your saved edits; an unsaved plan in the editor is replaced. **Edit plan** in the Plan card opens the AI's own plan
when your saved one can't be used.

Not every field of the Plan editor changes this song. The name, the key, the tempo, the metre and the sections (name, bars, order)
do. The prompt, genre, mood, target duration, instruments, constraints and the boxes of **Work to plan** don't: the AI has already
written its plan. If you change one of them, a line on the Compose with AI page names it before you press Approve. To have such a
change used, change the brief and ask for a new plan.

The **key** field takes a note with a mode (`F# minor`, `D minor`, `E dorian`, `E minor pentatonic`) or a short form (`F#m`,
`Bb`, `B-flat`). A note alone is a major key: `E` is E major. If you empty the field, the plan's key stays; where your key and the plan's differ, the box decides. Any other text,
such as `E and dark`, is refused.

A **section** row remembers which section of the AI's plan it came from, also after you save and open the plan:

| Your edit | Result |
|---|---|
| you rename a row, move it, or both | the row keeps its type, energy, harmony and other details; the tracks that play in it follow the new name |
| you exchange the names of two sections | the details stay with the row, not with the name |
| you add a row with a new name | the section has a name and a length only |
| you add a row with the name of a section that you removed | that section again, with its details |
| you add a row with the old name of a section that you renamed | the section has a name and a length only |
| two rows have the same name (capitals make no difference, except between two names that the AI's plan has itself) | refused, with both row numbers |
| a row has no name, or a name that a plan can't have, such as `my verse` | refused, with the row number and, if possible, a name that works (`my_verse`) |
| you remove a section that a track names | refused, also if another section now has its name |

You can keep a private list of artist, band and song names that no AI plan may hold. Write one name per line into a plain
UTF-8 text file `name-list.txt` and put it into `%APPDATA%\MidiGenesis` (Linux and macOS: `~/MidiGenesis`; or beside the settings file, if you started the
studio with one of your own). The studio reads it each time it asks for a plan or checks a repaired one, and says how many
names are checked. A plan with a listed name is refused like an invalid plan (`[plan.artist_reference]`, with the line). Capitals,
an underline or a no-break space in place of a blank, and a curly apostrophe make no difference; a hyphen does. If the
file cannot be read, the studio names it and asks nothing until you repair it or take it away. The names stay on this
computer: they are not sent, and they are not written to a song or an export. A refusal quotes only the plan's own words.
Songs that an AI writes as a whole (the Create sentence in the AI panel, the song factory) are not plans and are not checked for these names.

Without the studio, write or paste the plan into a `.mgl` file and validate it. The examples use the sample plan of
`examples/` in the source tree, copied to a folder `examples/` next to where you run the commands:

```console mg-verify host=windows,linux,macos
$ midigenesis mgl validate examples/morning_canon.mgl
ok examples/morning_canon.mgl warnings=0 notes=0
```

Over MCP, `mgl.validate` does the same on MGL text.

#### S1.5 Lint before compiling

The lint catches the deterministic mistakes before any compile and before any model is asked again: role gate ranges
and engine register minimums against the REGISTERs, one sustained harmony part per register band per section, theme
length against the loop and the section, bar sums and bar-line crossings, theme strong beats against the plan's
chords, duplicate names and the MIDI channel budget. Each finding has a fix hint. Lint errors exit 5; warnings alone
exit 0; the lint never changes the plan. Each problem is listed once, and the run ends with one summary line whose
counts cover the validation and lint lines above it. A directive that cannot change the notes (for example
`ENERGY a TO a`) is reported as `lint.directive.no_effect`, and a `CADENCE` that no track realises as
`lint.harmony.cadence_not_realised`.

```console mg-verify host=windows,linux,macos
$ midigenesis mgl validate examples/morning_canon.mgl --lint
...
lint examples/morning_canon.mgl errors=... warnings=... notes=...
```

Over MCP the same lint is `mgl.lint`. It also reports every error `mgl.validate` finds (an unknown engine, a missing
section or theme, an unknown key), with validate's code and line, and is never `ok` for a plan that `mgl.validate` refuses.

#### S3 Compile

Compile the plan with a seed. The research found that once the hook is written, the guards give the same values on
every seed, so spend variants on hook and engine options rather than seeds. When an engine cannot write a section
(for example a 2-bar intro below its minimum length), the compile uses a fallback and prints a
`warning mgl.compile.engine_fallback` line naming the section, track, engine and reason;
`midigenesis catalog ID` lists each engine's `min_section_bars=` and `min_register_span=`. Motif and phrase engines accept
`PARAM chord_snap = 1` to move off-chord strong-beat notes to chord tones (see the [MGL guide](../mgl/README.md)).

```console mg-verify host=windows,linux,macos
$ midigenesis mgl compile examples/morning_canon.mgl --seed 303 --out song.mid --project song.mgproj
wrote song.mid ...
```

In the studio, **Approve plan and generate** compiles the approved plan, and the specialist roles (melody, bass,
rhythm, orchestrator, form) write their tracks as proposals. Over MCP, `mgl.compile_candidate` compiles MGL text into
a candidate (it needs the candidate-write grant), and `evaluate.gate` runs the hard gate; a failed gate lists every
reason, including every range error.

#### S4 Measure

Measure the compiled song and read the numbers as alarms:

- `midigenesis analyze song.mid` prints the metrics; melody metrics read every Lead-role track merged and say which
  tracks they used.
- Melody bands from the research: `melody.stepwise_ratio` about 0.6 to 0.75 (the ceiling is a soft alarm) and
  `melody.interval_entropy` at least 0.5; `arrangement.register_collisions` low.
- Song-level guards and descriptors: `song.hook_recurrence`, `song.hook_distinctiveness`,
  `song.melody_strong_beat_chord_tones`, `song.melody_fit_section_min` (names the weakest section),
  `song.section_contrast`, `song.energy_curve_fit` and `longform.theme_recurrence` (unknown, not 0, when no theme
  notes are tagged).
- How each pitched part is played: `midigenesis analyze` and `evaluate.metrics` give `playing`, the shares of the time that a
  part sounds, rests or only plays shortened notes, then pedal presses, gate and overlaps. The border between the two kinds of silence is a convention.
- Over MCP: `evaluate.metrics` (with a track or section scope), `evaluate.diagnose` (bar and track slices),
  `score.summary` (which track plays in which section) and `metrics.styles` (the styles and their bands).
- Register collisions between tracks: `midigenesis mgl registers PLAN.mgl` suggests a register per track and prints
  the collisions before and after; in the studio **Tools > Register planner...** applies the suggestion as one undo
  step and leaves locked tracks alone; over MCP `mgl.registers`.
- Against the brief: `midigenesis adherence song.mid --brief brief.json` (or the plan `.mgl`) lists every tempo, key,
  meter, section, role and pitch-class item as met or not, with its region ([tutorial](quickstart.md#reference-tutorial-your-first-song)); over MCP
  `evaluate.adherence`.
<!-- mg2608:start -->
- Which section failed a structural ask: in the printed report, look in `structure` at its `items`. An item with
  `satisfied` false failed; `constraint` names the ask, `requested` and `actual` give the two values, and `hard` says
  whether it counts as a hard violation. Its `region` says where: `section` is the section label, `section_index` the
  section's number counted from 0, and `start_bar` to `end_bar` its bars (counted from 0, the end bar not included).
  A `section_index` of -1 means the ask is about the whole song, not one section. For the whole song at a glance, read
  `hard_violations` in `structure` and the `asks` list, where every ask appears once with `status` met, `not_met` or
  unmeasured. Revise the section the failed item names, then measure again.
<!-- mg2608:end -->

#### S5 Critique

A critique must quote the tool facts of S4 and come back as MGL changes, not prose. In the studio, the Review page
(**View > Workspaces > Review**) gathers the AI findings, alternatives and compare. Over MCP, an agent reads
`evaluate.diagnose` and `score.notes`, writes the changed plan and compiles it with `mgl.compile_candidate`. The
change is a candidate: it waits for your approval and never touches locked material.

#### S6 Revise

Repeat S3 to S5 at most 3 times, keep the best version and stop when no check improves. Offline, without a model,
`midigenesis_ws compose DIR --rounds 3` composes a song in a workspace and runs up to 3 critique/revision rounds itself,
each kept round a draft candidate (over MCP `song.compose_draft`, where `drums_follow_parts: true` makes the drums
follow the other parts); see the
[workspace command line](../cli/README.md#composing-a-song-with-revision-rounds). `evolve.refine` previews a
bounded refinement and `evolve.refine_keep` keeps its best state as a candidate; `evolve.search` and `evolve.rank`
use the melody guard bands by default and can require that the gate passes. Every revision is a candidate you
approve or reject in the Approvals tab.

#### S7 Select

Narrow the choice to two versions, then listen blind:

1. Optionally let a judge compare the top versions. `midigenesis judge flip --set SET.json --mock all --text`
   shows how the two-order judge works with test judges; a real judge asks every pair in both orders and a
   disagreement becomes a tie ([pairwise judge](engines.md#two-order-pairwise-judge-mg-631)).
2. Render the candidates with `midigenesis render song.mid --out song.wav`, build a blind package with
   `midigenesis listen package --variants VARIANTS.json --out out/listen/song1 --key out/listen-keys/song1.json`
   and keep the key away from the listening folder.
3. Fill the sheet and rank with `midigenesis listen rank --key out/listen-keys/song1.json --sheet out/listen/song1/sheet.csv --text`
   after listening. Only your choices determine the listening result.

Use 2 to 32 versions. For large sets, choose specific pairs to stay within 200 trials including repeats.
In `sheet.csv`, mark each trial `A`, `B` or `same`. Leave it blank to skip. Mark your own sheet `owner-run`.
Keep the key outside the listening folder. Ranking reads the sheet locally and leaves the project unchanged.

#### S8 Export

Save and export. `midigenesis mgl compile` already wrote the `.mid` and the `.mgproj`; `midigenesis render` writes a
WAV preview; `midigenesis midi-export song.mid --dir out/song1` writes one file per track into `out/song1` and makes
that folder if it is missing. In the studio use
**File > Guided export...**. Over MCP, `song.export` returns an approved candidate as MGL text and MIDI (base64)
only after you approved it in the studio; no MCP tool writes a file.

### An album

An album lives in one song workspace: a bible (album motifs as MGL THEME bodies, a harmonic signature, an instrument
palette, a tempo band and a key set) and an ordered track list. Each track is a branch `album-<id>`. The format and
every command are in the [workspace command line guide](../cli/README.md#albums-mg-629); a 4-track example is
`tests/fixtures/album/album.json`.

#### Create the workspace and the bible

Create the workspace with `midigenesis_ws create out/album --title "Lantern Hours"`. Write the bible as an
`mg.album/1` file (with 2 or 3 album motifs, each with its harmonic context, a tempo band, 3 to 5 related keys and
one metre) and save it with `midigenesis_ws album set out/album --file album.json`. Each later change names the
album revision it was prepared against (`--base TOKEN` from `midigenesis_ws album show out/album`) and is refused as
stale when the album changed in between. Album changes are yours: assistants can read the album but cannot change it.

#### Produce each track

Make every track with the song stages above, using the bible: reuse at least one album motif in each track,
transformed (transposed, inverted or augmented), and let the opener state the motifs untransformed. Add the finished
plan with `midigenesis_ws album add-track out/album --mgl first-light.mgl --id first-light --base TOKEN`; key, tempo
and energy come from the plan.

#### Sequence by the arc

`midigenesis_ws album sequence out/album` previews the order by the arc template `classic-v1` (the opener has the most
energy, energy alternates between neighbours, the tempo peaks inside the album, the closer is calmer); add
`--apply --base TOKEN` to save it. Key flow only breaks ties.

#### Check the album

`midigenesis_ws album check out/album` prints the arc report with every rule and the numbers that decided it.
`midigenesis_ws album metrics out/album` measures album motif recurrence across tracks (transposed or inverted) and
the energy, tempo and density curves. Both are guards and descriptors, not judgements of the album.

#### Listen to the album

The owner judges the album blind: the ordered sequence against a shuffled one, and "same album or not" on pairs of
tracks, with the listening loop of S7 (`midigenesis listen package` and `midigenesis listen rank`).

#### Export the album

`midigenesis_ws album export out/album --out out/lantern-hours` writes `NN-title.mid` and `NN-title.mgl` per track and
`manifest.json`, through a temporary folder, never over an existing folder without `--overwrite`.

### Claude Code over MCP

Claude Code (or another MCP host) can run the offline parts of the stages itself, acting as the planner and critic.
Register `midigenesis_mcp` as shown in [registering the server](../mcp/README.md#reference-registering-the-midigenesis-mcp-server-with-claude-code-and-claude-desktop); for a song workspace use
`midigenesis_ws_mcp --workspace out/song1 --grant-propose`. The servers have no shell, file or network tools.

- Read: `workspace.open_session`, `workspace.open_project`, `score.summary`, `score.sections`, `song.read`.
- Plan and check: `mgl.validate`, `mgl.lint`, `mgl.format`, `engines.search`.
- Compile and measure: `mgl.compile_candidate`, `evaluate.gate`, `evaluate.metrics`, `evaluate.diagnose`.
- Improve: `evolve.search`, `evolve.refine_keep`.
- Keep the result: `song.export` after you approved the candidate in the studio.

**What Claude Code gets.** Over MCP it can read titles, track names, all notes and the whole score, and it sends to Anthropic
what it reads. MidiGenesis does not ask you first and does not show the text. With `song.read` and `include_score` the whole
score goes out unchanged, also the author and comment fields. A stored chart text goes out with its comments. It can also list
the names of all projects below the folders that you name. The network mode of the studio does not stop this.

Without `--grant-propose` the workspace server is read-only. Compiling a candidate on the session server needs
`midigenesis_mcp --grant candidate.write`. No tool approves proposals or changes locks. No tool merges or writes the main
branch either, unless you start the workspace server with `--grant-merge BRANCH`: then the tools song.merge and song.promote
(tool names, not metrics; the server lists them only with that flag) can change the branch that you name, which can be
`main`. MidiGenesis does not ask you again before each merge, and the history names you as the author. See [what the flag allows](../mcp/README.md#workspace-server).

### Budget

One full song has been made with real providers (the real song production check, run on 2026-12-03 with
`claude-opus-5-5` and `qwen/qwen3.8-27b` in LM Studio; record `.autonomy/evidence/MG-642/real-song/summary.json`,
`campaign_totals`):

- one song (measured): 6 Claude requests, 21,690 input and 42,276 output tokens, 0.93228 USD (about 0.93 USD) at the
  prices entered for that run; 4 local Qwen requests (4,492 input and 14,089 output tokens, no charge); one run,
  so treat it as one data point, not a range;
- a 4-track EP (extended play record): about 3.7 USD of Claude use if each song costs what the measured song did (scaled, not measured);
- a 10-track album: about 9.3 USD on the same scaling (not measured).

Your cost depends on your prices, the model, how many revision rounds you run and how long the plans are. The
research lead's earlier estimates (0.10 to 0.25 USD per song, 0.5 to 1.0 USD per EP, about 3 USD per album) were made
before this run and are about 4 to 9 times lower than the measured song; do not plan with them. Run a 4-track EP
before an album. Every request reserves its budget first, and the cost view lists every attempt with where its
numbers come from.

### Not yet available

Provider batch campaigns (S3 variants for several briefs with a provider in one budgeted, resumable run) are in the
core and tested with test providers only; no command or studio action runs them yet. For many songs in one run, use the
song factory: it makes a plan that you approve once, with a limit on the number of songs, and a run you can continue
later. When you continue it, only songs that were not tried yet are sent; a rerun of a song, or the same songs as a new plan,
sends again and costs again. See [the command line page](../cli/README.md#song-factory-briefs-mg-3653).

The critic's MGL diff request exists in the core, but no command runs it yet. The album bible request has a command,
`midigenesis_ws studio album bible`, but only for a test answer or a recorded one, not for a real model. Write the bible
yourself, or with Claude Code, and save it with `midigenesis_ws album set`.

### Reference (generated)

Every MCP tool, metric and preset this chapter names, with its entry in the live catalogues. Regenerate with
the driver `tests/repo_check/r6-273/song_album_driver.cmake`
(`cmake -P` with `-DWRITE=ON`).

<!-- mg640:generated:start -->
| Kind | Name | Live catalogue entry |
|---|---|---|
| MCP tool (midigenesis_mcp) | `engines.search` | Searches the registered generator strategies (engines) by case-insensitive text over id, name, category and description, by category and by track role, in re... |
| MCP tool (midigenesis_mcp) | `evaluate.adherence` | Compares an opened project or candidate with a brief, item by item: the MG-084 prompt items (tempo, key against the key estimated from the notes with the dec... |
| MCP tool (midigenesis_mcp) | `evaluate.diagnose` | Recomputes one symbolic metric on bar, part and phrase slices and returns the slices that deviate from the typical value of their kind, ranked, with note ids... |
| MCP tool (midigenesis_mcp) | `evaluate.gate` | Runs the hard validation gate on an opened project or candidate: structural validity, optional required roles and exact length, playable ranges (optional), a... |
| MCP tool (midigenesis_mcp) | `evaluate.metrics` | Returns the symbolic registered metrics of an opened project or candidate in registry order (paged; filter by family or ids): value (omitted when unknown, ne... |
| MCP tool (midigenesis_mcp) | `evolve.rank` | Ranks the opened project and up to 16 of its candidates on stated objectives (more, less or a target band of symbolic metrics) by Pareto fronts, crowding dis... |
| MCP tool (midigenesis_mcp) | `evolve.refine` | Refines a region of a copy of an opened project or candidate with mutation catalog proposals (hill climbing, beam, simulated annealing or Pareto acceptance)... |
| MCP tool (midigenesis_mcp) | `evolve.refine_keep` | Runs exactly the refinement of evolve.refine (same input, same deterministic result) and keeps its best state as a temporary session candidate, so it can be... |
| MCP tool (midigenesis_mcp) | `evolve.search` | Searches region regenerations of an opened project (or candidate): each gene names a part, a section or bar range and 1..8 strategies; a genome picks a strat... |
| MCP tool (midigenesis_mcp) | `metrics.styles` | Lists every style evaluate.metrics accepts, sorted: whether it has calibrated bands, how many, how many are degenerate (no spread in the calibration values;... |
| MCP tool (midigenesis_mcp) | `mgl.compile_candidate` | Compiles MGL text with the existing compiler into a candidate. Session target (session_id, optional project_id): a temporary session candidate; an opened pro... |
| MCP tool (midigenesis_mcp) | `mgl.format` | Prints an MGL plan (text or JSON) in its canonical text or canonical JSON form. Comments are dropped and reported; reads no files and changes nothing. Plans... |
| MCP tool (midigenesis_mcp) | `mgl.lint` | Checks an MGL plan (text or JSON) before compiling: role gate ranges and engine register minimums against REGISTERs, one sustained harmony part per band per... |
| MCP tool (midigenesis_mcp) | `mgl.registers` | Suggests a REGISTER band per pitched engine track from a whole-mix layout (bass low, harmony in the middle, melody above, a high layer above the melody; one... |
| MCP tool (midigenesis_mcp) | `mgl.validate` | Loads MGL text or canonical JSON and runs the same checks as `midigenesis mgl validate`: semantic validation (names, references, engines, keys, chords, range... |
| MCP tool (midigenesis_mcp) | `score.notes` | Lists the notes of one track that start inside an optional 1-based inclusive bar range, ordered by start then pitch, with id, ticks, 1-based bar, tick in bar... |
| MCP tool (midigenesis_mcp) | `score.sections` | Lists the sections of an opened project or candidate in score order (label, type, 1-based start bar, bars, energy, tension, lock flag, active_tracks: tracks... |
| MCP tool (midigenesis_mcp) | `score.summary` | Summarizes an opened project (or one of its candidates): revision, title, key, tempo, meter, PPQ, bars, counts and per track name, role, channel, program, as... |
| MCP tool (midigenesis_ws_mcp) | `song.compose_draft` | Composes a full song offline with the built-in engines in durable stages (plan, foundation, rhythm, orchestration) and runs the critique/revision rounds (0..... |
| MCP tool (midigenesis_ws_mcp) | `song.export` | Returns a candidate the person approved in the studio as canonical MGL text (when its plan is attached) and a Standard MIDI File (base64, at most 180000 byte... |
| MCP tool (midigenesis_ws_mcp) | `song.read` | The head version of a branch: revision id, the revision token a change must be prepared against, plan state, a track summary and optionally the full canonica... |
| MCP tool (midigenesis_mcp) | `workspace.open_project` | Loads a listed project into session memory (parse + compile) and returns its revision and a short summary. The project file is read, never written. |
| MCP tool (midigenesis_mcp) | `workspace.open_session` | Opens an isolated session over the workspace roots the user configured when starting the server. Returns an opaque session id; projects, candidates and ids a... |
| metric | `arrangement.register_collisions` | descriptor, arrangement, scope song (pitched track pairs) |
| metric | `longform.theme_recurrence` | conformance, longform, scope section |
| metric | `melody.interval_entropy` | descriptor, melody, scope melody line |
| metric | `melody.stepwise_ratio` | descriptor, melody, scope melody line |
| metric | `song.energy_curve_fit` | guard, longform, scope section |
| metric | `song.hook_distinctiveness` | descriptor, longform, scope chorus vs non-chorus sections |
| metric | `song.hook_recurrence` | descriptor, longform, scope chorus sections |
| metric | `song.melody_fit_section_min` | guard, harmony, scope section |
| metric | `song.melody_strong_beat_chord_tones` | guard, harmony, scope melody tracks |
| metric | `song.section_contrast` | descriptor, arrangement, scope section or 8-bar block |
| preset | `pop` | Pop (popular, 4/4, 112 BPM) |
<!-- mg640:generated:end -->

### Related

- [Quickstart](quickstart.md), [AI composer guide](#ai-composer-guide), [MGL guide](../mgl/README.md),
  [MCP protocol](../mcp/README.md#reference-midigenesis-mcp-protocol-pin-and-compatibility-matrix), [workspace command line](../cli/README.md#reference-song-workspace-command-line),
  [pairwise judge](engines.md#two-order-pairwise-judge-mg-631), [blind listening](#s7-select), [prompt aliases](engines.md#reference-prompt-aliases-which-words-choose-a-preset),
  [genre profiles](engines.md#genre-profiles-mg-250).
- Research: `598407af0:docs/lab/production-strategy.md` and `598407af0:docs/lab/engineering-plan.md`.
- Specification: `specs/640-mg-640-song-and-album-guide/`.
