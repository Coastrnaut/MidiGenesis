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
and a request whose outcome is uncertain is never resent by itself.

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
- **A local model (LM Studio).** Start the LM Studio server with a chat model loaded. After you accept AI on the start
  screen, or when you open **AI settings**, MidiGenesis looks for LM Studio on this computer only (`127.0.0.1`, port
  1234 or your configured local port) and offers "Use local model <name>" with its context length and derived limits.
  Detection sends nothing to the model, and nothing changes until you confirm. A server on this computer needs no
  consent and no key.
- **Parameters.** Context window, output limit, timeout and similar values are derived for you from what the provider
  reports. **Advanced parameters** in the connect dialog shows each value with its source; you can change it and
  **Reset to automatic**.
- **AI settings** (next to the connection status) shows whether a key is stored (never the key), lets you replace,
  test or remove it, set up or remove the local model, and lists what is sent and to whom.
- **Budgets.** Requests are limited by count, tokens, cost, time and rate. Enter your own prices; see [Cost](#cost).

The status bar always shows the connection in words (for example **AI: offline** or **AI: connected, <provider>,
<model>**). When a provider fails, the studio says why, continues offline and offers **Retry**, which checks the same
provider once and never resends the failed request. More detail:
[provider operations](../lab/reference/guides/provider-operations.md).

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

- **Composer session panel** (the classic dock, below). It runs in memory and works without a workspace project. Staged
  changes live in the running studio until you approve them; each approval becomes one version of the song.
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
an approved local endpoint is used directly and Claude only after you allow it in the consent dialog; if you do not,
nothing is sent. Provider calls are limited by the session call budget. More detail:
[composer session panel](../lab/reference/guides/tutorial.md#composer-session-panel-mg-221).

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
run** and **Save & close**, each reachable by keyboard. Reopening never starts or resumes anything by itself.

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
- **Revoking** cancels the request in flight and queued ones. Granting again does not restart refused work.
- **Never on your behalf:** reopening a project, resuming a task, switching provider or choosing "retry" never grants
  consent.
- **Seeing the payload:** in the provider studio, **Show the payload before sending** shows the exact bytes; if
  anything differs at the moment of sending, nothing is sent.

## Cost

- **Prices are yours.** MidiGenesis ships no prices. Without a price, cost is shown as unknown. A request to a
  billable model with no price is refused before sending unless you tick "Send to a billable model without a price"
  in Provider studio (Cost and budget). A local LM Studio server is not billable.
- **Checked on an estimate.** Limits are checked against a preflight estimate (about one token per two characters of
  input, plus the full output limit). The provider can count more input tokens, so a limit can be passed slightly.
- **Reserve before sending.** In a workspace project every attempt first reserves its estimate in one save. If a limit
  could be crossed, or the reservation cannot be saved, nothing is sent. After the answer, the reported usage replaces
  the reservation.
- **Cost and token view** lists every attempt and the remaining caps per session, role and provider. Restarting or
  switching provider does not reset it; only an explicit renewal opens a new period.
- **Estimates only.** Your provider's own console is the authoritative bill.

## What is saved and when

In a song session of a workspace project:

- **Before a request is sent**, the request intent, its budget reservation and a journal entry are saved in one save.
  If saving fails, new requests pause.
- **A valid answer** is stored as a candidate with its proposal and usage before it appears. A failed answer stores
  only the failure code and usage.
- **Your decisions** (approve, reject, revise) are recorded. An approval is your commit against the candidate's base
  version, refused if the song changed meanwhile or a lock is touched.
- **A checkpoint** is saved every 10 seconds while there are unsaved changes (adjustable 2 to 60 seconds).
- **Save & close** pauses new work, saves a checkpoint and lists the open tasks.

Prompt and answer text is not stored unless you switch encrypted transcripts on (Tools > Transcripts, off by default).
Deleting transcripts never deletes musical work, versions, candidates or the audit record.

## Interrupted work

When you reopen a project with unfinished provider work, nothing is sent. The resume overview lists:

- **Requests with an unknown outcome** (sent, but no answer saved). The provider may already have billed them. You can
  retry only after confirming the possible duplicate charge, or abandon them. Agents cannot decide this for you.
- **Interrupted tool loops**, which resume from their last saved step; a propose tool is never run twice.
- **Provider pauses** (rate limit, spend limit, overload), pending until you choose: retry with the same provider,
  continue offline, switch provider (after its consent) or cancel.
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
[making a full song and an album](../lab/reference/guides/song-and-album.md).

## Limitations

- Cost figures are local estimates from your prices; MidiGenesis cannot see your provider's bill.
- What a provider or a local server keeps is outside MidiGenesis's control; see
  [privacy and security](privacy-security.md).
- Mock providers used in tests are labelled "protocol test, not a real model" and never count as model results.
