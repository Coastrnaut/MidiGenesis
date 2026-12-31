# Privacy and security guide

This guide covers what happens to your music and your words when you use a model provider, what MidiGenesis keeps,
what a project archive contains, and how API keys are handled.

MidiGenesis does not promise how long anyone keeps anything. It tells you what it stores itself, what it deletes when
you ask, and where copies can remain. What a provider keeps is the provider's own statement (see
[What providers say they keep](#what-providers-say-they-keep)).

## Defaults

Network access is off by default. Check the provider, endpoint and consent settings before sending data.
Treat imported MIDI, projects and model replies as untrusted input. The
[threat register](../architecture/threat-register.json) names the checks for each mitigation.
Report a vulnerability privately through the repository's GitHub security advisory form.

## Provider data flow

The studio offers AI generation first and falls back to offline. The safeguards:

- **Nothing before you accept.** The studio opens no outbound connection before you accept the AI offer in this
  session for a named provider. A stored earlier "yes" (setting `ai/onlineOffer/choice`, values `undecided`, `ai`,
  `offline`, holding no provider name, key or prompt text) only preselects AI; reopening the studio never contacts a
  provider by itself. The built studio is checked with `mg_repo_check offline-probe pre-acceptance`, which passes only
  with zero outbound connections before you accept. It looks every 5 ms, so it could miss a very short connection
  made outside the proxy path.
- **Cloud consent recorded.** Claude and servers on other computers also need your recorded consent for that
  destination and model.
- **The offline fallback is always announced.** Declining, a failed connection, a refused request, revoked consent or
  a refused provider switch moves the studio to offline composing with a message naming the reason; it never goes
  offline silently.
- **No automatic provider switch.** Only you switch provider, with the new provider's consent.
- **Another AI is shown first.** When a request of the studio window would go to another provider, destination or model
  than the last one, the window first shows the destination, the model, what the request is for, and what is known
  about what the recipient keeps and how sure that is. This also happens when you allowed that recipient before. "Do not
  allow" sends nothing and leaves the consent on record as it was.
- **Claude is offered, never used by itself.** When the model on this computer could not be reached and you have set
  up Claude, the next AI request asks whether that one request may go to Claude, with the model and the output limit. No
  is the default and sends nothing there. Yes allows one request; your AI settings stay as they are.
- **No automatic resend.** The studio repeats no request by itself, also not after a rate limit. Server errors, timeouts and dropped connections may already have been processed and charged: such a
  request is held as *outcome unknown* and sent again only when you retry and confirm the possible duplicate charge.

Each request then passes these layers, outermost first:

1. **Validation.** Malformed requests stop before anything is counted or sent.
2. **Audit.** A hash-only record of the exchange.
3. **Privacy.** Paths, e-mail addresses, keys and your Windows user and computer names become placeholders. Embedded
   raw media (audio or MIDI bytes, `data:` and `file:` URIs, long base64 runs) is refused. A text that is too long is
   refused too; it is never cut (see [Long texts](#long-texts)).
4. **Budget.** Limits are checked, and the worst case reserved, before sending.
5. **Consent.** Revoking cancels this window's request in flight and its queued ones. A request already on its way in another
   MidiGenesis program is not stopped. The studio looks at your withdrawals before each request
   (see [Withdrawing a consent](#withdrawing-a-consent)).
6. **Account failover.** Only for Claude key-file accounts, and only when a key is rejected.
7. **Guarded transport.** Allowlist, TLS and no redirects, applied before any connection exists. When the connection
   check in the provider window is refused this way, it shows the reason and what to do in plain words with the
   refusal code, never the address it was sent to (test_redirect_recovery_text).

**Settings that are lost or damaged.** What you once set to protect yourself is never treated as "not set". If the network
mode cannot be read, the studio stays offline, Claude Code too; a song batch that was started from the command line goes on.
If a request, token or cost limit cannot be read, no paid
request is sent until you check the values in the provider studio and press **Use these limits**; a free model on this
computer goes on. If the choice below cannot be read, the payload is shown. If the settings file itself is damaged, the
studio first keeps a copy beside it (`.damaged-1`, `.damaged-2` and so on; an earlier copy is never replaced) and tells you.
Then it writes the file anew, and you choose the mode, the limits, the payload choice and the transcript time again (type the
number of days, also when it is the one shown). If the damage happens while the studio is open, the copy is made first and the
window shows a warning; if it is met while the studio closes, you are told at the next start. If no copy can be made, the file
is left as it is and your changes are not kept. The copy holds everything your settings held; it stays on this computer, and only
you delete it. While the backup settings of your songs cannot be read, no song backup is deleted.
A file that was cut off counts as damaged. So that a missing line is never taken for "never set", the studio also keeps a small
record beside the settings (`.stored`, on Windows a value in the registry). It holds only the names of what you once set, no
values. If you delete the settings but not this record, you choose the mode and confirm the limits again. A new installation, and
settings of an earlier version, need nothing from you.

**Show the payload before sending** in the provider studio covers only **Check status** and the test batch of the same window. There
you see the exact bytes; if anything differs at the moment of sending, nothing is sent. Everything a model returns is untrusted: answers that call a tool not offered,
contain instruction-override text, or are malformed or oversized are dropped. Locks and your approvals still apply.

**Caching and batches (both off by default).** "Cache the repeated part of Claude requests" in the Models panel asks the
provider to keep a request's instructions and tool list for a few minutes. With a cost limit you must also enter the two
cache prices in the provider studio; a blank price is unknown, and the request is refused. No price is built in. On
2026-12-01 [Anthropic's price page](https://platform.claude.com/docs/en/about-claude/pricing) listed, for Claude Opus 5.5,
5.00 USD to write and 0.20 USD to read a million cached tokens. The provider studio also shows what your session would
have cost with nothing cached. Batches need your opt-in, your consent and a passed limit check. The offer
shows the request, the most it can cost and how long Anthropic keeps the batch data: up to 29 days after the batch is
made ([batch page](https://platform.claude.com/docs/en/build-with-claude/batch-processing), checked 2026-12-21).
MidiGenesis does not delete the batch there. An accepted offer is sent once, to the address in your settings. If the
answer is lost, the batch is shown as uncertain, counted at its highest cost and never sent again. "Get the batch
results" reads the results from the same address only.
A record of each batch is kept in the folder "batches" of the open song: names, hashes, highest amounts, the provider's
address and its name for the batch, never text or keys. Archives and backup copies do not hold it. When you open the song
again, an open batch still counts against your limits and you can get its results; nothing is contacted until you ask. A
batch whose answer never came is shown as uncertain and is not sent again.
If the record of a batch can't be written, the window names its file and tries it again at the next save. No new batch is
sent before. If MidiGenesis closes first, the batch is shown at the next start as it was last saved; it is not sent again.
When the song's folder is gone for good, close MidiGenesis and start it again.

## What is sent and what is not

**You can mark parts of a song as private.** A song with any private mark is not used by any AI feature: see
[Private parts](#private-parts) below. For a song without marks, what an AI gets depends on the action:

| Action | What is sent | Do you see the text first? |
|---|---|---|
| Tab **AI verbs**: Ask, Section edit, Global change | The **whole song**: title, real track names, section names and all notes, also when you change only a few bars. Also the comments inside its chart text, and a critique that you loaded | With Claude Code: yes, exactly. With the Claude API: you see the text before replacements (see below) |
| Tab **AI verbs**: Create, and **New song with AI** | Your sentence and the brief made from it. If the chart that comes back has errors: at most two repair requests, with the AI's own chart and the errors | As in the row above. You are asked before each repair request; **Show Details** holds its text |
| **Compose with AI** and *Generate > Compose...* | Your brief or prompt with the settings you chose. After a refused answer, one more request with the reasons; for **Compose with AI** it also holds the refused plan | No |
| **AI Regenerate**, **AI Vary**, **AI Revise** with the connected model | Your words, the chosen tracks with their **real names, also when Share track names is off**, their notes in the chosen bars and notes that sound into them, and the chords, tempo, meter and key there | No. You see only the bars, tracks, number of notes and size |
| The AI roles of the Composer | A summary or a list of findings, with section names. Track names are replaced by the role and a number. With **Let the AI use musical tools** (on at the start) many roles can also read the notes of any track, and most can read the song's plan with its title. The lead composer can read the whole chart, without its comments. Choosing tracks or bars does not limit this | No |
| Song batches | The brief, the instructions and an example chart; no song of yours | You can read each text, and you approve the whole plan once |
| `midigenesis_ws studio critique run` and `studio critique s5a` with a local model | `run`: findings with real track names. `s5a`: the whole plan file. Both go only to a model on this computer | No. `s5a` keeps the text in `prompt.json` |

If you do not want to share a song, mark it private.

**Share the title** and **Share track names** in the provider studio act only on **Check status** and the test batch. Those hold
no song. The two switches change nothing in the actions of the table.

**What changes after you have seen the text.** With Claude Code nothing: the text in the last window before **Send** is exactly
what goes out. With the Claude API, file paths, e-mail addresses, keys and your Windows names are replaced after the tab has
shown the text.

**Long texts are not cut.** A text goes out whole, or the request is refused before it is sent. The limits are in
[Long texts](#long-texts) below.

**Not sent by any of these actions:** API keys (only in the request header), audio, MIDI and project files, and the author and
comment fields of the project. Comments inside a chart text are not such a field: the tab **AI verbs** sends them. File paths
and e-mail addresses are replaced where the program recognises them.

**An assistant that you connect over MCP** (for example Claude Desktop) can read titles, real track names, all notes and the
whole score. MidiGenesis does not ask you first and does not show you the text. It replaces file paths and e-mail addresses only
in names, and not in every tool. When the assistant asks `song.read` for the whole score, everything goes out unchanged, also
the author and comment fields. A stored chart text goes out with its comments. The assistant can also list the names of all
projects below the folders that you name. What it sends on is decided by its own program. The
[MCP page](../mcp/README.md#grants-and-permissions) says which tools give what, and what an assistant may change.

**What was sent so far:** the provider window has a part "Requests since the program started". For each route used
(Claude API, local server, Claude Code) it shows three separate figures: how many texts were replaced before sending,
whether the address used is on this computer only, and how many network requests this program started. It also says
how many requests to each model were not sent because a text was too long. The Claude Code program makes its own connections,
so its network requests are shown as "not counted". The report holds counts, route names and model names only, is kept in memory
and is empty after a restart. It covers requests of the studio, not of the command line tools.

### Long texts

A text goes to the AI whole, or the request is not sent. With the Claude API and a local server, each message, the
instructions and each answer of a tool may have up to 400,000 bytes. A plain letter is one byte; a letter such as é takes two
or more. The size counts after file paths, addresses and keys are replaced.

If a text is longer, the request stops before anything is sent or booked, and you see how long the text is and what the limit
is (`privacy.text_too_long`). Choose fewer tracks or bars, or a shorter text, and ask again. In a conversation of several
requests, the earlier requests were sent and stay booked; only the request that is too long is not sent.

These routes have their own limit and also refuse instead of cutting:

- Claude Code: the prompt limit in its settings, at most 400,000 bytes.
- Song batches: 1,048,576 bytes.
- The first request of an AI role in the Composer: 8,192 bytes.
- `studio critique run` with a local model: 51,698 bytes. `studio critique s5a`: 48,000 bytes for the plan
  (`studio.critique.plan_too_long`).

The AI roles of the Composer work with a summary, not with the whole song. When the summary of the song is made, a value of
a constraint over 120 bytes is shortened; the summary says so beside it, with the full size (`shortened_from_bytes`). When a
role reads the song with a tool, an answer over 16,000 bytes is shortened and ends with "...". The AI sees both marks. The
studio shows neither; `midigenesis_ws studio role run --events` prints the full size of such an answer, also as
`shortened_from_bytes`.

A local server can have a smaller limit of its own. MidiGenesis does not know that limit; some servers then drop a part of
the text without saying so.

### Where copies are kept

| Where | What is kept | Who controls it |
|---|---|---|
| Your workspace project | Musical work, candidates, decisions and budget rows; the words of your briefs and of **AI Regenerate**, **AI Vary** and **AI Revise**; refused and unfinished plans, as a local draft for **Show refused plan**, also with transcripts off and not in a portable archive; the answers of the AI roles in the **Session** tab; the record of each AI exchange, without its text; transcript text only if switched on, encrypted | You |
| The folder `kept-edits` of the song, or of your application data folder when the song's folder cannot be written | Only while edits could not be saved: the music with these edits, their names, the time and the reason | You |
| The folder `claude-cli` in your application data folder | Only with Claude Code: every answer as plain text, and for each call one record line before the start and one at the end. Of an answer that a check denied only the record lines are kept, without its words. The folder is not in the song and stays when you delete the song; parts of an answer can also be in the song | You |
| The folder `claude-api` in your application data folder | Only with the tab **AI verbs** and the Claude API: your consent, one record per call without the request's text, and every answer as plain text. The folder is not in the song and stays when you delete the song | You: **Delete** in the answer area, or deleting the song's AI exchanges |
| The folder `compose-calls` in your application data folder | Only for songs without a song folder: one record per request of **Generate > Compose** with Claude, and per request of the composer session to a model on this computer (model, time, tokens, cost), without the text of requests or answers. A damaged record that you replaced, and the safety copy of an update, stay there too. You can delete the folder. If it held requests to Claude, Compose with Claude then sends nothing for songs without a song folder until you choose **Start a new count**. If it held only requests to a model on this computer, Compose with Claude works as before | You |
| The folder `compose-plans` in your application data folder | Only with **Generate > Compose** and Claude: every answer as plain text. The folder is not in the song and stays when you delete the song | You: **Generate > Kept AI plans...** shows and deletes the answers |
| The files `recovery.mgj`, `recovery-<number>.mgj` and `recovery.unreadable-<date and time>.mgj` in your application data folder | Songs without a song folder, as plain text, for the time after a crash. The one that the window uses goes when you save the song or close the studio normally. One that you keep for later, that can't be opened, or that was moved aside because it couldn't be read stays | You: delete the file |
| Your application data folder | Per-session transcript files of the provider studio (not saved by default) | You |
| A local model server | Whatever the server's settings keep | You, through the server's settings |
| Anthropic (Claude) | Whatever Anthropic's terms say | Anthropic and your agreement with it |
| An approved server on another computer | Unknown to MidiGenesis | That server's operator |

The in-app "What is sent and to whom" notice repeats the last column for the recipient you chose, in a line that starts
"Who controls what it keeps" (MG-2355).

### Private parts

Mark tracks, a section, a range of bars or the whole song with *Edit > Private parts...* in the studio, or with
`midigenesis_ws studio private add` ([commands](../cli/README.md#private-parts)).

**What a mark does.** A song with any mark, however small, is not sent to an AI. MidiGenesis has no way to send only the rest of
the song.

- Every AI action of the table above that is asked for in this song is refused, with a message that says why. This includes
  **Compose with AI**, **Create** and *Generate > Compose* in the marked song. It is refused before the question for consent,
  before a cost is counted and before anything is sent.
- **New song with AI** sends only what you type there.
- Models on your own computer are treated the same way. So is Claude Code.
- An assistant that is connected over MCP gets no tool answer about the song ([details](../mcp/README.md#songs-with-private-parts)).
- The marks are read again directly before each request. A request that waits or is tried again is refused too, if you set a mark
  in the meantime.
- A mark that cannot be read, or that lost its place, makes the whole song private until you settle it.
- A song batch still runs: it sends no part of the open song.
- Composing offline, playing, analysing and exporting work as before.

The panel or dialog where you start an AI says whether the song has private parts, above its button.

**Removing a mark.** Only a person can do it, in the same dialog or with `studio private remove`. The studio asks first and names what
AI features can see afterwards. Undo does not remove a mark. Older versions of the song are covered by today's marks. On
the command line, MidiGenesis refuses the removal when it can tell that an assistant runs the command.

**What a mark does not do.**

- It does not encrypt the file. A person who gets the song's folder, an archive or an export can open everything.
- It does not call back what was sent before you set it. The dialog names up to five earlier requests that the song has on record,
  also those to Claude Code from the AI panel. A song that was made in the New song window with an earlier version may have no link to
  the requests made there, so the dialog may not list them. It can then say "No earlier send of this song is recorded."
- A request that already runs is not stopped. Claude Code can continue by itself inside a request that was started before the
  mark was set.
- An assistant that can read files on your computer, such as Claude Code in a terminal, can open the song's files without
  MidiGenesis.
- A MIDI, MusicXML or audio file has no place for a mark. If you import such a file as a new song, nothing in it is private.
  Before a changed MIDI file goes back into a song with private parts, MidiGenesis asks whether to mark the whole song private.
- A text plan (`.mgl`) that is written from such a song starts with a comment line that says so. MidiGenesis refuses to give such a file to
  an AI, also when you paste its text into a sentence or a brief. If you delete the line, the file is a plain text like any other.
- Single notes cannot be marked. The smallest part is one bar of one track.

### Text that is kept without transcripts

Transcripts are off by default, but some text is kept all the same. It is plain text, not encrypted.

- **Your briefs.** When you ask for a song plan from the brief, or use the quick start, the words of the brief are kept in
  the song's prompt history. The **History** tab of the Composer lists them. **Delete words** erases the text of one
  entry; the song does not change. The same words can still stand in other entries of the list, in the brief, in saved song
  plans, in composer sessions, and in a title or folder name made from them. MidiGenesis can't erase them there: plans and
  sessions are records that are only added to. Archives you make later contain them too.
- **Refused and unfinished plans.** When the AI's answer to a plan request can't be used, because it was refused, cut
  off or holds no plan, its text is kept in the song so that you can read and repair it with **Show refused plan**. At
  most the first 64 KiB are kept. An answer that a safety check refused, or a server's reply that can't be read, isn't
  kept. After a repair that brought no usable plan, the plan that came first is the one that is kept.
- **Your words for AI Regenerate, AI Vary and AI Revise** are kept in the song with the record of the action.
- **Refused answers.** For Vary, Regenerate and Revise with AI, the notes of a refused answer and the reason are kept.
- **Answers of a session that can be resumed.** The song's record of the run holds the answers that arrived, except one
  that broke off or that a safety check refused, so that Resume doesn't ask for them again.
- **Answers of the AI roles.** When a run of the **Session** tab in a song folder asks a model that can cost money, the song keeps every answer of
  the roles, and what the roles read from the song with their tools. An interrupted run can then go on without asking again for these answers.
  With a model on your own computer the song keeps them only in some runs, for example in a resumed one or in one from an AI plan with tools.
  They stay in the song after the run has ended, without a time limit. No command deletes them, **Delete all records...** neither.
  They are in every archive (also a portable one), every backup and every copy of the song folder, but not in an exported `.mgproj` file.
- **Claude Code.** Every answer is kept as a file in your application data folder. Parts of an answer, such as the chart, can also be
  in the song; see the next section.
- **The Claude API in the tab AI verbs.** Every answer is kept as a file in your application data folder; see
  [the tab AI verbs with the Claude API](#the-tab-ai-verbs-with-the-claude-api).
- **Claude in Generate > Compose.** Every answer is kept as a file in your application data folder. **Generate > Kept AI plans...**
  shows and deletes these files.
- **What an AI wrote into the song.** The chart, the song plans that were saved, and the findings and summaries of the composer roles
  are kept in the song.


### Claude Code (subscription)

The studio can use the Claude Code program on this computer, with your own Claude subscription, instead of an API key. It
is off by default. You turn it on in **AI settings** with **Use Claude Code (subscription) for the studio's AI actions**.
The settings then show the program, its version, the folder and the command that each send will start; it is on after you press
**Turn on Claude Code**.
**Find Claude Code** only asks the program for its version and its list of options. You enter the full model name yourself.

**Which actions use it.** The tab **AI verbs**, creating a song with AI on the Create page, and song batches. **AI Regenerate**,
**AI Vary**, **AI Revise**, **Compose with AI** and the Composer's roles never use it, also when the box is ticked. They use the
Claude API or the local server that you set up.

**What is sent.** The instructions and the song text of the action you chose. Before every send a window shows exactly this
text, after file paths, e-mail addresses, keys and your Windows user and computer names were replaced. It also shows the
calls left and your five-hour and weekly usage. Nothing goes out until you press **Send**; **Cancel** is the default. The
window asks Claude Code for your usage when it opens. This can take a few minutes, and **Send** waits for it. Before you have
given your consent for a song, Claude Code is not started: press **Send**, answer the question, look at your usage and press
**Send** again. If your usage can't be read, the window says why and nothing is sent. You can also type both figures in from
Claude Code. Claude Code sends the text to Anthropic over its own connection. MidiGenesis never reads the sign-in of Claude
Code. Its own tools are switched off for these calls, and it is told not to save the session. A call may run for 10 minutes. When Claude Code
writes nothing for 5 minutes, the window says so; the call goes on until it ends or you press **Stop**. What Anthropic keeps follows from your agreement with Anthropic.

**Your consent.** Before the first send for a song you are asked once. The question also says where the answers are stored
and that the song can contain parts of them (**What is kept** below). Your consent holds for this song, this version of Claude
Code and this model, also after a restart. When you apply a song in the window **New song with AI**, the consent you gave there goes
with that song. The next song from the same window asks again. When an update of the studio changes the text of the question, you are asked
again. **Withdraw consent** in AI settings withdraws it for all songs, and **Revoke all** in the Provider studio does so too.

**Limits.** You set them in AI settings.

- Sending pauses at 95 % of your five-hour usage. You can set it lower, not higher.
- Sending stops at 100 % of your weekly usage. This is fixed.
- Sending stops when Claude Code reports that your account uses extra usage, which could cost money
  (`cli.usage.extra_usage`). It stays stopped for 24 hours, also when you type in other figures.
- **Your call cap** limits the number of calls (0 means no cap). It counts all calls since you first used Claude Code here and
  never starts again at 0. When it is reached, raise the number to go on. **Largest request** limits the size of one request.
- Sending needs a usage reading that is less than 10 minutes old and was taken after the last send. The studio reads it
  from Claude Code's own report, or you type it in. If the one in the window is too old, **Send** shows you a new one first.
- If an API key for Claude is set in the environment of the computer, nothing is sent (`cli.api_key_source`).

**How to stop.** **Stop** ends a running send. It still counts as a call and is not sent again. No other AI is used in its
place. To stop using Claude Code, clear the checkbox in AI settings. The network mode **Offline** also stops it
(`net.offline`), and so does **Local only** (`net.local_only`), because Claude Code sends to Anthropic. Both also stop a send that
is running; it may still be charged. Song batches that you start in the studio are stopped too. Choose **Approved remote** to use
Claude Code. If you never chose a network mode, the list shows **Not chosen yet** and Claude Code is not stopped; a note below
the list and the last window before **Send** say so.

**Offline** and **Local only** in the studio do not stop a song batch that was started from the command line; it goes on
sending to Anthropic. To stop it, run `factory stop` with its run folder.

**What is kept.** The answers are kept as files in your Windows user account. SONG-ID is the internal id of the song. For a
song made in the window **New song with AI** it is the id of that window's temporary song, not of the saved song:

```text
%APPDATA%\MidiGenesis\MidiGenesis Studio\claude-cli\projects\SONG-ID\provider\claude-cli
```

| File | Holds |
|---|---|
| `replies/call-N.txt` | The answer of call N, as plain text |
| `replies/call-N.stream.jsonl` | The raw output of Claude Code, only after a failed or stopped call. An answer that a check denied is not kept here: its words are only in the AI panel's window |
| `started.jsonl` | One line per call before Claude Code starts: time, call number, model, version, kind of request and a fingerprint; no text. Later lines say that a call was not started, that you were told about it, or which song a call of the New song window went into (its number, no title) |
| `calls.jsonl` | One line per call at its end: time, model, version, options, usage and fingerprints; no text. For a denied answer also the reason, its size, its fingerprint and its tokens |
| `refusals.jsonl` | One line per send that was refused before it started |
| `outcomes.jsonl` | One line per result: used, refused or failed; no text |

One file is for all songs: `claude-cli\provider-calls.jsonl` in the same application data folder. It gets one line per call before the call starts:
model, settings and what is known about the server, no text. If the line can't be written, nothing is sent.

They stay when you delete the song, with **Delete** in the library or by deleting its folder. No setting turns them off, and
they have no expiry date. Delete the files yourself when you do not need them; the song does not change. An archive
(`.mgarchive`), a backup and a copy of the song folder do not hold these files.

**Tools > Claude Code replies...** lists the kept answers for all songs, also after a restart, and shows and copies their text. It changes, deletes and
sends nothing.

**What the song itself holds.** Parts of an answer are also stored in the song, some of them before you accept them:

- When you apply a new song, the song keeps the chart of the answer word for word. When the answer is only a chart, without the
  lines `BEGIN CHART` and `END CHART`, that is the whole answer.
- When you let the AI write a song from a brief with **Write**, two things are stored at once in a draft of the song: its chart, and
  the brief it was written from (also when the AI filled it in). Of a brief of 12,288 bytes or more only a fingerprint is stored.
- A changed section (**Edit the selected bars**) or a whole song changed with **Change the whole song** is stored in the song
  before you apply it. Discarding it takes it off the list of candidates; the song's history keeps it.

These parts are in every archive, backup and copy of the song.

**Imported songs.** When the song came from a MIDI file, a MusicXML file or a song text, MidiGenesis asks whether you have the
right to send it. The AI actions in the editors and the composer session ask once per song until you close MidiGenesis; the tab
**AI verbs** asks before each send. The answer is **No** unless you choose **Yes**. A yes is written to `send-rights.jsonl` with the time and
fingerprints, without text. This also holds for the Claude API. It cannot ask for a song made from a plan or a chart that was
itself made from an imported file (`mgl decompile`, `chart-import`): the plan or chart does not say that it was imported, and
MidiGenesis takes the song as yours. Check the rights yourself before you send it.

**Batches.** A song batch (**Make a batch of songs**, or the **Song factory** tab) with Claude Code asks once for the whole
plan, not before every send. It keeps the text of each request and each answer in its run folder. When you start the batch
again, only songs that were not tried yet are sent. A rerun of one song sends it again and costs again under the same approval.
The same batch as a new plan sends every song again, costs again and needs its own approval. The plan says this before you
approve.

### Withdrawing a consent

A withdrawn consent never comes back by itself. Each withdrawal is kept in the folder `consent-withdrawals`, beside the file with
your consents (`consent-store.json` in your application data folder). It is a small file with a number: what you took back, whether
in the studio or on the command line, and when. It names no key, no account, no song and no folder. No program changes or removes
these files.

- **Revoke all** in the Provider studio takes everything back: AI providers, AI verbs, Claude Code and approved song batches. It also
  works while you are Offline. **Revoke consent** takes back the consent for the provider and model shown, and what builds on it: the AI
  verbs with that model. **Withdraw consent** in AI settings takes back Claude Code, for songs and song batches.
- A line below the buttons says what happened. When the withdrawal can't be stored, it says why. The studio
  then tries to remove the consents from its own files, and in that window nothing is sent without a new yes. An approved song
  batch, or another MidiGenesis program that is open, may still use the old consent, also after a restart: press the button again when
  the cause is gone.
- A request that is running in this window is stopped, also one of Claude Code. It may be charged, and it is not sent again. An answer
  of Claude Code that had arrived whole is kept. A song batch ends before its next song.
- A new yes works at once, without a restart. What was refused or stopped doesn't start by itself, and your limits go on counting.
- A paid batch that is still with the provider stays in the list. **Get the batch results** and **Stop the batch** ask for your
  consent first.
- Before each request every open window and program looks there. A consent counts only if no later withdrawal covers it.
- If a withdrawal is damaged or missing, the studio can't know what it took back. Then your earlier consents don't count, and you are
  asked again. If the folder can't be read at all, nothing is sent.
- On the command line `studio consent withdraw` takes everything back at once, the same as **Revoke all**.
- A studio started with `--profile <folder>` keeps its own consents and its own withdrawals in that folder. **Revoke all** there takes
  nothing back in your usual studio, and the other way round.
- A request that is already on its way in another program is not stopped. An older version of MidiGenesis doesn't know the folder.

### The tab AI verbs with the Claude API

This tab has its own consent and its own cost limit.

- **Consent.** You are asked once for each song. A consent given in the window **New song with AI** goes with the first song you
  apply there. The question names the model, the account that pays, the cost limit and the
  highest possible cost of this request. The account has the name you see in the provider studio: its e-mail address from
  the key file, or "Windows Credential Manager key". The question comes again when you change the model, the limit, the
  account or the key, and when an update of the studio changes the text of the question. A new key for the same address
  counts as another account. Each song keeps one consent: after you allow a second account, the question comes again for the
  first one. The cost limit counts for all accounts together. The stored consent recognises the account by a checksum; it
  holds neither the account's name nor any part of the key.
- **Cost limit.** It is **Max cost** in the provider studio. The label there says "Cost limit, this window and the open song (0 = unlimited)", but for
  this tab that is not right: everything the tab ever sent through the Claude API counts, for all songs and all sessions, and
  with 0 it sends nothing. Raise the number to go on. It also sends nothing when the model has no price, and it stops after
  Anthropic refused a request because of spending.
- **What is kept.** The folder `claude-api` in your application data folder holds your consent, the song's title, one record per call and
  booking, the outcome of each action and, for imported songs, your yes to sending them. It holds no text of requests. The AI's answers are
  in it as plain text. `song-stored` and `stored-songs.jsonl`: which songs were stored from the requests of a New song window
  (their numbers, no title).
  Each song has its own spending record (`claude-api/projects/<song>/budget-journal.jsonl`); the older shared record
  `claude-api/budget-journal.jsonl` is kept and only read. The cost limit counts all of them together, so it is the same limit
  for every song. When one of them can't be read, nothing is sent.
  The record of requests also holds which action asked, the branch, the version, the bars, the lanes, what was allowed to
  change and the chart's format. It holds no text.
- **Requests whose record wasn't closed.** When you open a song, the studio lists the requests of this song that were sent
  but whose record was never closed, for example because the studio stopped during the send. It names the time, the model,
  the key label and the amount set aside, and says for each group what is known: started, with nothing that shows how they
  ended (the studio may have stopped, they may still be running in this or another window, or their end couldn't be saved), ended with no known outcome, not in the spending
  record, spending record can't be read, answered and booked, or ended without a charge. Nothing is sent again by itself;
  the box has only **OK**. Requests of other songs are not shown, except a request sent for a new song that wasn't stored:
  it is shown at every opening, marked as such, until it is settled.
- **An answer from the Claude API** is saved as plain text (not encrypted) before it is shown. It is in
  `claude-api/projects/<song>/replies/` in your application data folder, outside the song. The file holds the answer as it
  came, also personal data that it repeats; the program adds no key and no request to it. It stays until you delete it: with
  Delete in the answer area, or by deleting the song's AI exchanges, which deletes used and unused answers. Once the window is
  closed, answers of the window **New song with AI**, of songs without a song folder and of deleted songs can only be deleted by
  hand in that folder. The file is in no song archive and no song backup. When you open the song again, the AI verbs panel shows the newest answer you didn't use,
  and you can show or copy it there; the status line says how many wait, and where. An incomplete or refused answer is shown
  once. For a song without a song folder, only the folder is named. If the folder can't be written, nothing is sent. If saving
  fails after the answer came (a full disk), the answer is only in the window, and the studio asks before it is lost. It is lost
  only if the program crashes or the power fails first.

## What providers say they keep

- **Claude.** Requests go to Anthropic at `api.anthropic.com` under your own key and agreement. Anthropic states that
  API inputs and outputs are deleted within 30 days, with exceptions such as flagged content (kept up to 2 years)
  and legal requirements, and its terms say it may not train models on customer content. MidiGenesis cannot know your
  organization's arrangement, so retention of a given request is unknown to it.
- **Local server (LM Studio).** Requests go to the server on this computer, but LM Studio may keep its own log of prompts and
  replies (its `logSensitiveData` setting). MidiGenesis's settings do not cover that log; the consent text and the
  privacy summary show whether the setting reads as on, off or unknown.
- **Another computer.** Its logging, retention and forwarding are unknown to MidiGenesis.

Sources, quotes and what you can do for each recipient: [provider privacy notice](#reference-provider-privacy-notice).

## Transcripts and retention

Both transcript mechanisms are **off by default**.

**Workspace transcripts**: Encrypted transcripts (Tools > Transcripts) are off by default. When you switch them on for a song, one encrypted copy of each request and answer is kept in that song. This is how they work:

- Switched on, the project keeps the redacted request and answer text of each exchange for 1 to 365 days (30
  suggested). Each transcript's expiry is fixed when it is saved.
- When an answer broke off, the part that came is kept, redacted and encrypted in the same way.
- Text is encrypted with the Windows data protection API for your Windows account. If encryption is unavailable,
  nothing is saved; there is no plaintext path.
- The list shows metadata only and never decrypts. **Delete selected**, **Delete all** and **Delete expired** ask
  first. Deleting overwrites the ciphertext and never touches the music, versions, candidates, history or audit.
- **Delete all records...** removes the short record without text of
  every AI exchange and every transcript with it, also when transcripts are off. The music, its versions, candidates,
  history and what was spent stay; the song then no longer tells which exchange an accepted score came from. The stored answers
  of the Claude API for this song are deleted too, also those you didn't use. The answers of the AI roles stay in the song.
  Records outside the song stay: its folder in `claude-api` (your consent and one record per request, none of the words; the cost
  limit needs it) and its folder in `claude-cli` (Claude Code's answers as plain text; you can delete them yourself). The window names both folders.

**Older per-session files** (provider studio): redacted files in your application data folder, written only when you set
**Keep transcripts** to 1 to 365 days there, and today only by **Check status**. The studio deletes entries that are older: when
it starts, after each new entry and every hour. It asks first when a new setting would delete entries, and for entries from
before the update. **Delete all transcripts** in the provider studio removes all of them.

**What deletion cannot reach:** backups or archives you made with transcripts included, files you copied, database
journal pages not yet checkpointed, and anything a provider or LM Studio keeps under its own rules.

## Archives, backups and exports

- A **portable archive** (`.mgarchive`) carries no transcripts and no records of AI exchanges by default. It does carry the answers of the AI roles, see
  [Text that is kept without transcripts](#text-that-is-kept-without-transcripts). A **protected**
  archive keeps both; its transcripts are ciphertext that opens only for the same Windows account. Archives made before
  this rule can hold the records (never their text) and still open.
- **Backups** exclude transcripts unless you include them and keep the records without text. **Project exports** never include them.
- Archives and backups hold no API keys, account e-mail addresses or personal paths; the workspace stores only opaque
  provider profile ids.
- An archive is written to a temporary name, verified, then renamed. An existing file is refused; on the command line
  `--overwrite` replaces it.

## Credentials

- **Credential Manager.** A Claude API key is stored in the Windows Credential Manager entry
  `MidiGenesis/claude-api-key`, for this Windows user on this computer. Invalid keys are refused and not echoed.
- **This session only.** When the key can't be stored there, the connect window lets you keep it until the studio closes. It is
  then in the studio's memory only; the settings note that this happened, without any part of the key. A key that is stored
  later is not used until you confirm it. A batch that was sent with such a key is noted there too, by the name of its record.
  After a restart, "Stop the batch" and "Get the batch results" use no other key for it by themselves: they ask you for the key of
  the account that sent it.
- **Key file (opt-in).** A plain-text key file with one account per block. Keep it out of git; only its path and the
  chosen account's e-mail are saved in settings.
- **Which key is used:** every page uses the account chosen in the Models panel: your explicit choice, then the first key-file
  account, then the Credential Manager key. If that account cannot be used, nothing is sent and no other key is used.
  One exception: when Anthropic rejects the key of a key-file account, the studio can move to the next account of the file. It
  tells you so.
- **Masked and redacted.** Keys show as `sk-ant-…` plus the last four characters and are replaced by a placeholder in
  diagnostics, audit records and transcripts.
- **Never in projects.** Keys are never written to projects, exports, archives, logs or settings.

## Audit records

**Not switched on yet.** The project has a table for audit rows, but the studio and the command lines do not fill it. What
is kept of a request today: its reservation and use in the budget rows, and for Claude Code one line in
`started.jsonl` before the start and one in `calls.jsonl` at the end, in your application data folder (see [Claude Code](#claude-code-subscription)).

When it is switched on, every exchange through a project adds one row: provider, model, profile id, mock flag, SHA-256 fingerprints of the
request and response, tool names, usage, outcome and failure code. Rows never hold prompts, answers, tool arguments,
keys, e-mail addresses or paths. MidiGenesis never edits or deletes audit rows.

A provider can answer with another model than the one asked for. The provider window, audit tables, song run records and
AI drafts therefore keep both names, the served model and the pinned (or requested) one, and say when they differ. When an
answer names no model, that is said too; the requested name is never shown as the served one.

## Recorded fields

The session audit and the developer wire log store hashes, identities, counts, timings and outcomes by default. These
records hold prompt and answer text only when you switch transcripts on, and then redacted. The lists below are the exact
JSON fields written, checked against the code. Other files of the song do hold text; see
[Text that is kept without transcripts](#text-that-is-kept-without-transcripts).

| List | Fields | Stored |
|---|---|---|
| `kAuditRecordFields` | `seq`, `provider`, `provider_kind`, `mock`, `model`, `schema_hash`, `request_hash`, `request_hash_version`, `request_hash_v1`, `response_hash`, `tools`, `stop_reason`, `stop_reason_raw`, `latency_ms`, `failure_code`, `failure_kind`, `failure_status`, `request_id`, `usage`, `selection`, `pinned_model`, `pin_held`, `capability_probe`, `provider_class`, `runtime`, `weight_format`, `quantisation`, `capability_fingerprint`, `effort_sent` | Every session audit record, by default. Hashes are SHA-256 fingerprints; `request_hash_version` says how `request_hash` was made: 2 (written now) also covers the tool calls and tool results of each turn, so a replay notices a different tool result, and 1 (audits written before it, which have no such field) covers each turn's role and text only; `request_hash_v1` keeps the version-1 value beside a version-2 one, so a stopped replay can say that only a tool call or tool result differs; `tools` holds tool names only; `request_id` is secret-redacted; `latency_ms` is the measured time of the provider call and is left out for older (format 1) audits, where it is unknown. `selection` says why the run's model was chosen (`pinned`, `newest`, `best_available` or `none`), `pinned_model` is the pinned id, `pin_held` is false only when a pinned run requested or was served another model (such a request is refused before it is sent), and `capability_probe` is always `not_probed`: MidiGenesis sends no probe request. `provider_class` is `mock`, `replay`, `local`, `cloud` or `offline`; `runtime`, `weight_format` and `quantisation` are the local-model configuration the run declared (redacted, at most 64 characters) on `local` records, `unknown` when a local run declared none and `not_applicable` for every other class; they are never probed. `capability_fingerprint` is `mg.capfp/1:` and the SHA-256 of the provider's and model's capability facts the request was checked against (`none` for the offline provider, `unknown` in older audits); a request asking for a setting those facts mark unsupported or unknown is refused before it is sent (`capability.unsupported`, `capability.unknown`). `effort_sent` is the effort setting the call carried when it was handed to the network (Claude `low` to `max`; a local model `off`, `low`, `medium` or `high`), at most 16 characters, and `null` when none was sent; read it beside the served `model`. `studio audit export` writes a content-free JSON-lines copy (counts, codes and identities only; see [the studio command line](../cli/README.md)). |
| `kAuditRecordOptionalFields` | `requested_model`, `previous_capability_fingerprint`, `model_reported`, `effort_accepted`, `cache`, `connect_ms`, `first_byte_ms` | Session audit record, only when they apply: `requested_model` when the provider served a different model id than the one requested or pinned (the requested id, kept beside the served `model`); `previous_capability_fingerprint` on a `capability.changed` refusal, the run's first provider-and-model fingerprint (then `capability_fingerprint` holds the changed one, also without the tool schemas); `model_reported` is written only as false, when an accepted answer named no model (then `model` is the model that was asked for).; `effort_accepted` only on a call to a local server that was handed a reasoning setting: `honoured`, `ignored` or `unknown`, read from the server's own reasoning report (no extra request; an effort level is never marked ignored); `cache` only on a Claude call made with prompt caching on: `prefix` true, `kind` `ephemeral` and the `marked` places (`system`, `tools`, `turn:<n>`, the song-context turn); `connect_ms` and `first_byte_ms` only when the request reached the network: milliseconds from the start of the transport to the connection taking the request and to the first byte of the answer, never more than `latency_ms` and never part of a hash. |
| `kAuditTranscriptFields` | `request`, `response_text`, `tool_calls`, `stop_reason`, `usage`, `redaction_altered` | Only with transcripts switched on, inside a `transcript` object of the record: the redacted request and answer text, tool calls with their arguments, and whether redaction changed the answer. |
| `kRunSetupFields` | `prompt_format`, `system_hash`, `brief_hash`, `tools`, `tool_schema_hash`, `output_schema_hash`, `budget`, `model_requested`, `effort`, `temperature`, `max_output_tokens`, `provider_class`, `mock`, `contract_changed`, `contract_fingerprint` | Once per session audit, in a `run_setup` object, from the first request that was handed to the provider. No text: the system prompt, the brief, the tools and the output schema are SHA-256 fingerprints of the redacted texts, and `tools` holds tool names. `prompt_format` and `budget` are `null` when the app declared none, `effort` and `temperature` when none was sent. `contract_changed` is true when a later request of the same run used another system prompt, brief, tool set or output schema. `contract_fingerprint` is one fingerprint over the prompt format, prompt, brief, tools, output schema and budget caps. `studio audit compare` puts two runs side by side only when these agree, names every field that differs, and ranks nothing. Audits written before this object read as setup unknown. |
| `kWireDispatchFields` | `event`, `id`, `target`, `provider`, `model`, `max_tokens`, `input_upper_estimate`, `tools_offered`, `turns`, `system_chars`, `worst_usd`, `utc` | Developer wire log of the real-provider validation tool, one line before each call. Counts only, no text. |
| `kWireDispatchOptionalFields` | `budget_profile_sha256`, `role`, `request_key`, `attempt` | Wire log dispatch line, only when they apply: with a budget profile (`--budget-profile`) the SHA-256 of the profile file, so a reader can tell which limits the request ran under (the owner quote of a share opening never appears); `role` is the role label of the request (`plan` for an AI song's plan calls), a local label that is never sent; with a checkpoint (`--checkpoint`), `request_key` (the request's checkpoint key, the same in every process of a resumed run) and `attempt` (the run's `--attempt`). |
| `kWireResultFields` | `event`, `id`, `target`, `ok`, `request_id`, `response_model`, `stop_reason`, `usage_reported`, `input_tokens`, `output_tokens`, `cache_creation_tokens`, `cache_read_tokens`, `reasoning_tokens`, `tool_calls`, `wall_ms`, `charged_usd`, `max_tokens`, `utc` | Wire log, one line after each call. `wall_ms` is the measured time of the call; `max_tokens` is the output limit granted to the call. |
| `kWireResultOptionalFields` | `tool_names`, `window`, `failure_code`, `failure_kind`, `failure_message`, `http_status`, `failed_before_sending`, `role`, `request_key`, `attempt`, `visible_chars`, `tools_offered`, `reasoning_reported`, `notes_parsed`, `candidates`, `diagnosis`, `price_unknown`, `key_missing_usd`, `failure_message_withheld` | Wire log result line, only when they apply: tool names (no arguments), the window task label, for a failure its code, kind, a secret-redacted message of at most 400 characters and the HTTP status, the request's role label, and with a checkpoint its `request_key` and `attempt` (as on the dispatch line). |
| `kWireNoticeFields` | `event`, `kind`, `text`, `utc` | Wire log, one `key_ring` line when the Round 6 key ring rolls over to the next key or stops, written before the first call on the next key. `text` holds key labels, the reason and amounts only, never key text. |

## Files of the full-song developer command

The developer tool's full-song command (`real_validation fullsong`) also writes these files into its output folder. They
stay on your computer and hold no key:

| File | Holds |
|---|---|
| `records/` | The answers as the model wrote them (also rejected ones), the result of each request, the song, and for every note where it came from; `manifest.json` lists the files with their SHA-256 |
| `tool-results.jsonl` | One line per musical tool call: its arguments, at most the first 4096 bytes of its result, and the SHA-256 of the whole result |
| `usage.tsv` | One line per request sent to Claude: the request id, the cost limit reserved before sending and the token counts reported afterwards; no text |

In `records/`, `snapshot.jsonl` and `supersede.jsonl` are always empty on this route.

These files contain musical text from the model, so treat the folder like the song itself. Only hashes and paths are
meant to be shared.

The tool keeps what it spent in two more files, the spend file and its budget journal (the same name with `.journal`).
They hold request names, times, amounts, token counts and short failure messages, but no prompt, no answer and no key.
When the two differ, for example after a power cut, the next paid run stops with `budget.records_disagree` and names the
requests. `real_validation spend-total --spend-file FILE --reconcile-spend REQUEST` then books the higher amount of that
one request in both files. It only adds lines, sends nothing, and is never run for you.

Do not add, remove or change keys in the app or with `studio keys` while a paid run is going.

## Check a run folder before you share it

`mg_evidence record-scan` is a developer command that looks through one file or a whole folder before you give it to somebody
else. It only reads, and it sends nothing.

```text
mg_evidence record-scan <file or folder> --personal <your own list>
```

It looks for four kinds of text: keys and passwords (`key`), request ids of a provider (`request_id`), paths of your computer
(`absolute_path`), and your account name, your computer's name, e-mail addresses and the entries of your own list
(`personal`). The list is a text file with one entry per line. The report names the file and the line, never the text itself.

| Exit code | Meaning | What to do |
|---|---|---|
| 0 | Everything was read and nothing was found | You can share the folder |
| 5 | Something was found | Open each named line and remove what should stay private |
| 7 | A part could not be read, or the folder could not be checked | Unpack or convert that part, or leave it out, and run it again |

**Paths that count:** `C:\...` and `C:/...` with any drive letter, `\\computer\share`, `/home/...`, `/Users/...`, `/root/...`,
`/mnt/c/...`, `/c/...` and `file://` addresses. Other beginnings, such as `/tmp/...`, `/var/...` or `/Volumes/...`, are not
reported. If they matter to you, put the beginning on your list without a slash at its end, for example `/Volumes`.

**What it can miss:**

- A name with accents is found only as you wrote it: `É` and `é` are different. Put every spelling on your list.
- Some logs, often those copied from a web page, contain leftovers of colour codes such as `[36m`. A path directly behind one is
  not found. Check the original log, or put a space behind each code.
- A path at the very start of a comment on one file inside a zip can be missed. Unpack the zip and check the files.
- What is said or played in a recording is not checked.

**False hits:** some lines will be harmless. A WAV file with real sound is nearly always reported, because its data looks like a
path by chance. You cannot mark a hit as harmless. Make a copy of the folder, change the text or leave the file out there, and
check the copy again. For a WAV file, leave it out and read its title and comment yourself.

## Limitations

- MidiGenesis cannot see what a local server forwards or what a provider keeps.
- Redaction works by patterns and can miss unusual formats, so read the text before you send, where the program shows it.
- Audit rows protect against mistakes in the app, not against direct editing of the project file.
- Secure delete covers the database file; copies made outside MidiGenesis, and the drive's own handling of
  overwritten blocks, are outside its control.

More detail: [provider operations](ai-composer.md#reference-provider-operations-budgets-resilience-local-servers-privacy-and-audit) and the
[full privacy and security reference](#reference-privacy-and-security-guide-mg-576).

## Reference: Privacy and security guide (MG-576)

This guide covers what happens to your music and your words when you use a model provider, what MidiGenesis keeps,
what a project archive contains, and how API keys are handled. It describes behaviour that exists and is tested on
main; each statement is listed with its source and test under "Source facts". The full threat model is
[tests/resources/generated/engineering/security/threat-model.md](../../tests/resources/generated/engineering/security/threat-model.md) (MG-144).

MidiGenesis does not promise how long anyone keeps anything. It tells you what it stores itself, what it deletes when
you ask, and where copies can remain. What a provider keeps is the provider's own statement, quoted with sources in the
[provider privacy notice](#reference-provider-privacy-notice).

### Provider data flow

#### AI offered first, nothing sent before you accept (MG-585)

Since the owner amendment of 2026-12-01 the studio offers AI generation first and falls back to offline; it is no
longer offline-only until you dig out a setting. The safeguards that stay:

- **Nothing before you accept.** The studio opens no outbound connection before you accept the AI offer in this
  session for a named provider. A stored earlier "yes" (per-user setting `ai/onlineOffer/choice`, values `undecided`,
  `ai`, `offline`, holding no provider name, key or prompt text) only preselects AI; reopening the studio never
  contacts a provider by itself.
- **Cloud consent recorded.** Claude and servers on other computers still need your recorded consent for that
  destination and model (step 5 below) in addition to accepting the offer.
- **The offline fallback is always announced.** Declining, a failed connection, a refused request, revoked consent or
  a refused provider switch moves the studio to offline composing with a message that names the reason and how to
  use AI again; it never goes offline silently.
- **No automatic provider switch.** The studio never moves your work from one provider to another on its own (remote
  or local); only you switch, with the new provider's consent.
- **No automatic resend of uncertain requests.** A request whose outcome is unknown is never sent again by itself.
  Each Claude API call record keeps a resend key (never sent to the provider); a resend of an uncertain call needs that
  key, is allowed once while the record is still open, and passes the same consent and cost limit as a first send. The
  studio has no resend button yet (MG-1364).
  After a rate limit (HTTP 429) the request fails with its reason, and you start it again. Server errors (500/502/503), timeouts (408, 504, client timeouts), connections dropped after
  sending and streams that ended early may already have been processed and charged: the request is held as *outcome
  unknown* and is sent again only when you choose retry and confirm the possible duplicate charge.

The rule is one Qt-free object (`mg::ai::OnlineOfferPolicy`). It is checked by `core.online_offer` and, on the built
studio, by `mg_repo_check offline-probe pre-acceptance --studio <midigenesis_studio.exe>`, which launches the
studio with the offer pending and passes only with zero outbound endpoints and zero proxy attempts
(`release.offline_pre_acceptance`; polling observer, so a connection opened and closed between two 5 ms samples outside
the proxy path could be missed).

#### Request layers

Until you accept the offer and a provider is enabled, the transport policy stays in its offline mode and every request
is refused before any connection (`net.offline`). When a role uses a provider, its request passes these layers,
outermost first, built by one provider factory:

1. **Validation.** Malformed requests stop before anything is counted or sent.
2. **Audit.** A hash-only record of the exchange (see "Audit records").
3. **Privacy.** Paths, e-mail addresses, keys and your Windows user and computer names are replaced by placeholders.
   Embedded raw media (audio or MIDI bytes, `data:` and `file:` URIs, long base64 runs) is refused before sending
   (`privacy.raw_media`). A text that is too long is refused before sending and never cut (`privacy.text_too_long`).
4. **Budget.** Limits are checked before sending; with a workspace project the worst case is reserved first.
5. **Consent.** Claude and servers on other computers are contacted only with your consent for that destination and
   model; revoking cancels this window's request in flight and its queued ones (`consent.revoked`). A request already on its way
   in another MidiGenesis program is not stopped.
6. **Account failover.** Only for Claude key-file accounts, and only when a key is rejected (HTTP 401 or 403).
7. **Adapter and guarded transport.** The network policy (allowlist, TLS, no redirects) is applied before any
   connection exists.

If you tick **Show the payload before sending** in the provider studio, you see the exact bytes of **Check status** and of the
test batch in the same window; if anything differs at the moment of sending, nothing is sent (`payload.mismatch`). It does not cover other
requests.

Everything a model returns is untrusted. Before musical code sees it, an answer that calls a tool not offered
(`response.unexpected_tool`), contains instruction-override text (`response.injection`), is malformed, oversized or
badly encoded is dropped. Locks, your approvals and the workspace service still apply to anything that passes.

### What is sent and what is not

It depends on the action: the tab **AI verbs** sends the whole song, **AI Regenerate**, **AI Vary** and **AI Revise** send the
chosen tracks and bars with their real names, and the Composer's roles send summaries and what their tools read. An assistant
over MCP can read the whole score. A text that is too long is refused, never cut. The table is in
[What is sent and what is not](#what-is-sent-and-what-is-not) above. A song with a private mark is not sent at all: see
[Private parts](#private-parts).

API keys go only in the request header, never in the body. Audio, MIDI and project files are not sent.

**Where it is kept:**

| Where | What | Who controls it |
|---|---|---|
| Your workspace project | Musical work, candidates, decisions, budget rows; the words of your briefs and of **AI Regenerate**, **AI Vary** and **AI Revise**; refused and unfinished plans, as a local draft, also with transcripts off and not in a portable archive; the answers of the AI roles in the **Session** tab; the record of each AI exchange, without its text; transcript text only if you switched transcripts on, encrypted | You |
| The folder `kept-edits` of the song, or of your application data folder when the song's folder cannot be written | Only while edits could not be saved: the music with these edits, their names, the time and the reason | You |
| The files `recovery.mgj`, `recovery-<number>.mgj` and `recovery.unreadable-<date and time>.mgj` in your application data folder | Songs without a song folder, as plain text, for the time after a crash. The one that the window uses goes when you save the song or close the studio normally. One that you keep for later, that can't be opened, or that was moved aside because it couldn't be read stays | You |
| The folder `claude-cli` in your application data folder | Only with Claude Code: every answer as plain text, and for each call one record line before the start and one at the end. Of an answer that a check denied only the record lines are kept, without its words. The folder is not in the song and stays when you delete the song; parts of an answer can also be in the song | You |
| The folder `claude-api` in your application data folder | Only with the tab **AI verbs** and the Claude API: your consent, one record per call without the request's text, and every answer as plain text. The folder is not in the song and stays when you delete the song | You: **Delete** in the answer area, or deleting the song's AI exchanges |
| The folder `compose-calls` in your application data folder | Only for songs without a song folder: one record per request of **Generate > Compose** with Claude, and per request of the composer session to a model on this computer (model, time, tokens, cost), without the text of requests or answers. A damaged record that you replaced, and the safety copy of an update, stay there too. You can delete the folder. If it held requests to Claude, Compose with Claude then sends nothing for songs without a song folder until you choose **Start a new count**. If it held only requests to a model on this computer, Compose with Claude works as before | You |
| Your application data folder | Per-session transcript files of the provider studio (not saved by default) | You |
| A local model server on this computer | Whatever that server's own settings keep | You, through the server's settings |
| Anthropic (Claude) | Whatever Anthropic's terms say; quoted in the privacy notice | Anthropic and your agreement with it |
| An approved server on another computer | Unknown to MidiGenesis | That server's operator |

### Transcripts and retention

There are two transcript mechanisms. Both are **off by default**.

**Workspace transcripts**: Encrypted transcripts (Tools > Transcripts) are off by default. When you switch them on for a song, one encrypted copy of each request and answer is kept in that song. This is how they work:

- When you switch them on, the project keeps the redacted request and answer text of each exchange, for a retention
  you choose from 1 to 365 days (30 suggested). The expiry of each transcript is fixed when it is saved; changing the
  retention later does not re-date existing ones.
- Text is encrypted with the Windows data protection API for your Windows account before it reaches the project file.
  If encryption is unavailable, the transcript is not saved at all; there is no plaintext path. A transcript is refused if redacting it
  again would still change it (for example, if a key were still in the text).
- The list shows metadata only and never decrypts. **Delete selected**, **Delete all** and **Delete expired** each ask
  first, with No as the default. Deleting overwrites the ciphertext with zeros and removes the row, and the database
  runs with secure delete on. It never touches the music, versions, candidates, history or the audit record.
- The window says how many records without text the song holds. **Delete all records...** removes the short record without text of
  every AI exchange and every transcript with it, also when transcripts are off. The music, its versions, candidates,
  history and what was spent stay; the song then no longer tells which exchange an accepted score came from. The stored answers
  of the Claude API for this song are deleted too, also those you didn't use. The answers of the AI roles stay in the song.
  Records outside the song stay: its folder in `claude-api` (your consent and one record per request, none of the words; the cost
  limit needs it) and its folder in `claude-cli` (Claude Code's answers as plain text; you can delete them yourself). The window names both folders.
- The ciphertext opens only for the same Windows account, normally on the same computer; with a roaming profile it
  may open on another computer of that account.
- Every control in the dialog can be reached by keyboard and has an accessible name.

**Older per-session files** (provider studio sessions): redacted JSON files in your application data folder, written only
when you set **Keep transcripts** to 1 to 365 days, and today only by **Check status**. The studio deletes entries that are
older than that: when it starts, after each new entry and every hour. It asks first when a new setting would delete entries, and
for entries from before the update. If you say no, those entries stay, and **Delete the kept transcripts** removes them later.
**Delete all transcripts** removes all of them; to remove one, delete its file.

**What deletion cannot reach.** Deleting in MidiGenesis does not reach copies that already exist elsewhere: earlier
backups or archives you made with transcripts included, files you copied, journal pages of the database that have not
been checkpointed yet, and anything the provider keeps under its own terms. Those copies can remain until you remove
them or until the provider's own rules apply.

**Local server log.** With the local server (LM Studio), LM Studio may keep its own log of your prompts and replies
(its `logSensitiveData` server setting); MidiGenesis's transcript, redaction and deletion settings do not cover that
log. The consent text and the privacy summary state this and show whether the setting reads as on, off or unknown;
see the [provider privacy notice](#local-server-on-this-computer-lm-studio-and-qwen-example).

### Archives, backups and exports

- A **portable archive** (`.mgarchive`) is one file with a verified snapshot of the project. By default it carries no
  transcripts and no records of AI exchanges: the transcript tables, the transcript settings and the audit rows are
  removed from the copy. It does carry the answers of the AI roles, see
  [Text that is kept without transcripts](#text-that-is-kept-without-transcripts). A **protected** archive keeps the rows, and the transcripts as ciphertext only; it opens only
  for the same Windows account. Archives made before this rule can hold the rows (never their text) and still open.
- **Backups** follow the same rule: transcripts are excluded unless you include them for that backup. A backup stays with
  you and keeps the audit rows, so that restoring it loses nothing.
- **Project exports** never include transcripts or their settings.
- Archives and backups hold no API keys, account e-mail addresses or personal paths. The workspace itself stores only
  opaque provider profile ids, never credentials.
- An archive is written to a temporary name, verified, and only then given its final name. An existing file is refused; on
  the command line `midigenesis_ws export --format archive --overwrite` replaces it.

### Credentials

- **Credential Manager.** The default home of a Claude API key is the Windows Credential Manager entry
  `MidiGenesis/claude-api-key`, for this Windows user on this computer. Keys are checked before storing (printable,
  20 to 512 characters, no spaces); a rejected value is not echoed. Deleting the key takes effect at once.
- **Key file (opt-in).** You can choose a plain-text key file with one account per block. It is plaintext at rest:
  keep it out of git and on your own computer. Only its path and the chosen account's e-mail are saved in settings.
- **Which key is used:** every page uses the account chosen in the Models panel: your explicit choice, then the first key-file
  account, then the Credential Manager key. If that account cannot be used, nothing is sent and no other key is used.
  One exception: when Anthropic rejects the key of a key-file account, the studio can move to the next account of the file. It
  tells you so.
- **Masked and redacted.** Keys are shown as `sk-ant-…` plus the last four characters. Every loaded key is registered
  for redaction, so diagnostics, audit records and transcripts show a placeholder instead.
- **Never in projects.** Keys are never written to projects, exports, archives, logs or settings. A start-up migration
  moves any key found in old provider settings into Credential Manager and erases it from the settings file. If the key store
  can't be read, refuses the key or holds something that isn't a usable key, a usable key stays in the settings file until a
  later start can move it or finds a usable stored key; the Models panel says so. Nothing stored is overwritten.

### Audit records

- **Not switched on yet.** The studio and the command lines do not fill the project's audit table. A request leaves its
  budget rows, and with Claude Code one line in `started.jsonl` before the start and one in `calls.jsonl` at the end, in your
  application data folder. The points below describe the table.
- Every exchange through a project chain adds one row: provider, model, profile id, mock flag, fingerprints (SHA-256)
  of the request and response, tool names, usage, outcome and failure code. Rows never hold prompts, answers, tool
  arguments, keys, e-mail addresses or paths.
- A row can be linked to the exact stored result, and the stored bytes re-hash to that fingerprint.
- MidiGenesis never edits an audit row and deletes none by itself; deleting transcripts leaves them intact. You can
  delete all of them at once (Tools > Transcripts, **Delete all records...**). This protects against
  mistakes in the app, not against someone editing the file directly.

### Recorded fields

The table under [Recorded fields](#recorded-fields) lists the exact JSON fields. `mg_repo_check audit-fields` (CTest
`docs.audit_fields`) fails when it differs from the lists in `include/midigenesis/ai/audit.h` and
`tests/tools/real_validation.h`, and `core.provider_ops` and `test_real_validation_connect` check the lists against the
JSON actually written.

### Threat model alignment

The threats below are entries of the MG-144 register (`docs/architecture/threat-register.json`); every test named here is
one the register lists for that threat. `mg_repo_check threat-model` (CTest `governance.threat_model`) checks
the register and that the generated model is current.

| Threat | What could go wrong | Tests |
|---|---|---|
| T01 | Text in a prompt makes a model change the plan outside what was asked | `test_ai::promptCompiler`, `test_security::requestAndPlanFuzz`, `backlog.r8_065.ac01` |
| T09 | Silent network use or remote fallback | `test_consent::noRequestBeforeOptIn`, `test_consent::revokeCancelsInFlightAndQueuedWork`, `test_consent_dialog::showsEverythingAndDefaultsToDeny` |
| T10 | The API key is stored in plain text, written to a project or printed in logs | `test_credentials::secretNeverPersistedInPlaintext`, `test_credentials::claudeFailureTextIsRedacted` |
| T11 | Remote calls and their cost cannot be reviewed afterwards | `test_audit::recordsEveryExchange`, `test_audit::noTextWithoutTranscript` |
| T20 | A hostile MGL plan or patch crashes the compiler or is applied halfway | `test_mgl_transaction::atomicityAtEveryPosition`, `test_mgl_transaction::randomTransactionsProperty`, `test_mgl_patch::randomPatchProperty`, `test_mgl_robustness::adversarialCasesFailBounded`, `test_mgl_robustness::textAndJsonFuzzCampaign`, `cli.r6_mgl_fuzz_modes` |
| T25 | A plain-text key file is committed or its keys leak | `policy.repo_hygiene`, `test_key_file::settingsPersistPathAndEmailOnly` |
| T26 | Workspace transcripts in plaintext, readable by another account, or deleted with the music | `test_transcript_dpapi::failingCipherStoresNothing`, `test_transcript_dpapi::dpapiRoundTripAndForeignContexts`, `test_transcript_controls::deletionKeepsSongCandidateHistoryAndAudit` |
| T27 | Archives, backups or exports leak transcripts or credentials | `test_workspace_portable_transcripts::defaultArchiveCarriesNoTranscript`, `test_workspace_portable_transcripts::protectedArchiveKeepsCiphertextOnly`, `test_transcript_controls::exportExclusionRule`, `test_workspace_archive::noSecretsOrPaths` |
| T28 | Reopening or resuming sends requests or grants consent | `test_consent_gate::resumeNeverReauthorizes`, `test_resume_routing_sqlite::toolLoopResumesAfterReopenAtEveryPoint`, `core.resume_routing_standalone` |
| T29 | Duplicate charges after a crash, or overspending through concurrent chains | `test_provider_budget_sqlite::twoHandlesCannotOverspend`, `test_provider_budget_sqlite::interruptedAttemptsRecoverAsUncertain`, `test_resume_routing_sqlite::linkedChargeSurvivesReopen` |
| T30 | A model with tools changes the song, writes main or calls tools not offered | `test_mcp_role_tools::toolLoopStagesProposalOnly`, `test_mcp_role_tools::notOfferedToolNeverRuns`, `core.workspace_service_standalone` |
| T31 | Project audit missing, untraceable or holding text | `test_provider_audit_sqlite::auditSurvivesRestartAndLinksExactResult`, `core.provider_audit_standalone` |
| T32 | A request carries a song with private parts, metadata or raw media | `test_private_gate::unknown`, `test_private_gate::saved`, `test_private_routes::r1_ask`, `test_context_minimization::privacyLayerRefusesRawMedia`, `test_context_chain::rawMediaRefusedBeforeTheAdapter` |

T01 and T20 were open until MG-2338. Every way a model's MGL plan or patch can reach a song checks it first and refuses
an invalid one with its reason (`backlog.r8_065.ac01`). That check does not judge whether a valid change is what you asked
for: a model's change waits as a proposal, and you decide. Notes that a model proposes without a plan are not MGL; the
score and lock checks of T30 cover them.

### Limitations

- A real check with a second Windows account (that another account cannot open transcripts) is owner-only; automated
  tests stand in with a different entropy and foreign or damaged ciphertext.
- MidiGenesis cannot see what a local server forwards or what a provider retains.
- Audit rows protect against mistakes in the app, not against direct editing of the project file.
- The secure-delete behaviour covers the database file; copies made outside MidiGenesis, and the drive's own handling
  of overwritten blocks, are outside its control.

### Related documents

- [AI composer guide](ai-composer.md): local or cloud, modes, what is saved and when.
- [Provider privacy notice](#reference-provider-privacy-notice): recipients and what each provider says it keeps.
- [Provider operations](ai-composer.md#reference-provider-operations-budgets-resilience-local-servers-privacy-and-audit): every pipeline layer in reference depth.
- [Threat model](../../tests/resources/generated/engineering/security/threat-model.md) and [threat register](../architecture/threat-register.json).

### Source facts

Checked by `mg_repo_check guide-facts --guide privacy-security` (CTest `docs.guide_privacy_security`).

| Claim | File | Symbol | Test | Code |
|---|---|---|---|---|
| The factory builds one chain in a fixed layer order | `include/midigenesis/qt/provider_factory.h` | `validation -> audit` | `tests/qt/test_provider_factory.cpp::layerOrderClaudeFullChain` | - |
| Offline mode refuses before any connection | `src/qt/llm.cpp` | `net.offline` | `tests/qt/test_netpolicy.cpp::offlineDefaultMakesZeroConnections` | `net.offline` |
| Nothing is contacted before the AI offer is accepted (MG-585) | `src/ai/provider/online_offer.cpp` | `offer.not_accepted` | `tests/core_standalone/online_offer_check.cpp::defaults` | `offer.not_accepted` |
| The whole offline journey works by keyboard, with spoken names and announcements in words (MG-2422) | `include/midigenesis/shell/offline_journey.h` | `checkJourney` | `backlog.r8_149.ac01` | `journey.no_keyboard_path`, `journey.unnamed`, `journey.silent`, `journey.key_clash`, `journey.too_long`, `journey.unknown_path` |
| No automatic switch to another provider (MG-585) | `src/ai/provider/online_offer.cpp` | `offer.switch_refused` | `tests/core_standalone/online_offer_check.cpp::switches` | `offer.switch_refused` |
| Hosts must be on the allowlist | `src/qt/netpolicy.cpp` | `net.not_allowlisted` | `tests/qt/test_netpolicy.cpp::endpointTable` | `net.not_allowlisted` |
| Redaction wrapper before any adapter | `include/midigenesis/ai/privacy.h` | `class PrivacyFilteredProvider` | `tests/unit/test_privacy.cpp::filteredProviderSendsOnlyRedactedText` | - |
| Paths, e-mail addresses and personal terms are redacted | `src/ai/consent/privacy.cpp` | `[personal]` | `tests/unit/test_privacy.cpp::redactsEmailsSecretsAndPersonalTerms` | - |
| Tempo and mood words (slow, upbeat, dreamy, 92 bpm and the like) stay in a brief; a personal term you list that is also such a word is still removed and counted as a conflict (MG-1364) | `src/ai/consent/privacy.cpp` | `intentConflicts` | `backlog.cap_0078.ac04_redact_personal_term_brief_keeping_i` | - |
| Raw media is refused before sending | `src/ai/consent/privacy.cpp` | `privacy.raw_media` | `tests/unit/test_context_minimization.cpp::privacyLayerRefusesRawMedia` | `privacy.raw_media` |
| A text that is too long is refused before sending, never cut (MG-4314) | `src/ai/consent/privacy.cpp` | `textTooLongFailure` | `tests/ai/privacy/never_cut_check.cpp::refused` | `privacy.text_too_long` |
| Library only, not used by the product: scoped context carries only the selection | `include/midigenesis/ai/context_scope.h` | `buildScopedContext` | `tests/unit/test_context_minimization.cpp::onlySelectionShared` | - |
| A request about a song with a private mark is refused before it is sent | `src/ai/consent/private_gate.cpp` | `private.part` | `tests/qt/test_private_gate.cpp::saved` | `private.part` |
| A request that does not say whether it holds a part of a song is refused | `src/ai/consent/private_gate.cpp` | `private.no_statement` | `tests/qt/test_private_gate.cpp::unknown` | `private.no_statement` |
| Library only, not used by the product: title, track names and metadata are withheld by default | `include/midigenesis/ai/context_scope.h` | `ScopedContext` | `tests/unit/test_context_minimization.cpp::metadataTitleAndNamesNeverByDefault` | - |
| Consent revocation cancels in-flight and queued requests | `src/qt/consent.cpp` | `consent.revoked` | `tests/qt/test_consent.cpp::revokeCancelsInFlightAndQueuedWork` | `consent.revoked` |
| The payload sent equals the approved preview | `src/qt/payload.cpp` | `payload.mismatch` | `tests/qt/test_payload_inspector.cpp::approvedPayloadIsSentByteForByte` | `payload.mismatch` |
| Answers calling tools not offered are dropped | `src/ai/provider/response_isolation.cpp` | `response.unexpected_tool` | `tests/unit/test_response_isolation.cpp::unexpectedToolDenied` | `response.unexpected_tool` |
| Instruction-override text is dropped | `src/ai/provider/response_isolation.cpp` | `response.injection` | `tests/unit/test_response_isolation.cpp::injectionDenied` | `response.injection` |
| Response limits can be tightened but never disabled | `include/midigenesis/ai/response_isolation.h` | `struct IsolationLimits` | `tests/unit/test_response_isolation.cpp::limitsAreBoundedNeverDisabled` | - |
| A refused answer leaves the song, its note identities and its locks unchanged (MG-2534) | `include/midigenesis/workspace/song_fingerprint.h` | `songFingerprint` | `backlog.r8_261.ac02` | - |
| A role that only critiques cannot edit, whatever tools it was offered (MG-2534) | `src/orchestration/result_ingestion.cpp` | `ingest.role_action` | `backlog.r8_261.ac03` | `ingest.role_action`, `orch.songtool.not_permitted` |
| Every provider route has two refusals of a tool that was not offered (MG-2534) | `include/midigenesis/ai/provider_routes.h` | `providerRouteTable` | `backlog.r8_261.ac01` | `response.unexpected_tool`, `tool.unknown`, `ingest.tool_call` |
| After a refusal, only the person may ask again, and only on an unchanged song (MG-2534) | `include/midigenesis/orchestration/correction_offer.h` | `askAgainRequest` | `backlog.r8_261.ac05` | `orch.correction.not_permitted`, `orch.correction.decided`, `orch.correction.accepted`, `ws.service.stale` |
| Workspace transcripts: retention 1 to 365 days | `include/midigenesis/workspace/transcripts.h` | `Status configure(bool enabled, int retentionDays);` | `core.transcript_vault_standalone` | `ws.transcript.retention` |
| No cipher, nothing stored | `include/midigenesis/workspace/transcripts.h` | `class TranscriptVault` | `tests/qt/test_transcript_dpapi.cpp::failingCipherStoresNothing` | - |
| The cipher is the Windows data protection API | `include/midigenesis/qt/transcript_cipher.h` | `class DpapiTranscriptCipher` | `tests/qt/test_transcript_dpapi.cpp::dpapiRoundTripAndForeignContexts` | - |
| Listing never decrypts | `src/gui/transcript_controls.h` | `class TranscriptControlsDialog` | `tests/gui/test_transcript_controls.cpp::listAndDeleteWithoutDecrypting` | - |
| Deletion keeps music, history and audit | `src/gui/transcript_controls.h` | `class TranscriptControlsDialog` | `tests/gui/test_transcript_controls.cpp::deletionKeepsSongCandidateHistoryAndAudit` | - |
| Transcript controls defaults and accessible names | `src/gui/transcript_controls.h` | `class TranscriptControlsDialog` | `tests/gui/test_transcript_controls.cpp::defaultsApplyAndAccessibility` | - |
| Deleted text is overwritten; secure delete is on | `src/workspace_qt/sqlite_store.cpp` | `PRAGMA secure_delete = ON` | `tests/qt/test_transcript_dpapi.cpp::vaultOnWorkspaceFile` | - |
| Older per-session transcripts: retention 0 (off) to 365 days | `include/midigenesis/qt/transcripts.h` | `retentionDaysValid` | `tests/qt/test_privacy_payload.cpp::transcriptRetentionOffByDefault` | - |
| Older per-session transcripts can be purged and deleted | `include/midigenesis/qt/transcripts.h` | `class TranscriptStore` | `tests/qt/test_privacy_payload.cpp::transcriptPurgeAndDelete` | - |
| Exports exclude the transcript tables and settings | `src/workspace/transcripts.cpp` | `"provider_transcripts", "transcript_settings"` | `tests/gui/test_transcript_controls.cpp::exportExclusionRule` | - |
| Archives exclude transcripts by default | `include/midigenesis/workspace/archive.h` | `ArchiveTranscripts transcripts = ArchiveTranscripts::Excluded;` | `tests/workspace_qt/test_workspace_portable_transcripts.cpp::defaultArchiveCarriesNoTranscript` | - |
| A protected archive keeps ciphertext only | `include/midigenesis/workspace/archive.h` | `KeepProtected` | `tests/workspace_qt/test_workspace_portable_transcripts.cpp::protectedArchiveKeepsCiphertextOnly` | - |
| Backups exclude transcripts unless included | `include/midigenesis/workspace/backup.h` | `bool includeTranscripts = false;` | `tests/workspace_qt/test_workspace_backup.cpp::readOnlyOpenerAndTranscriptOptIn` | - |
| Archives hold no secrets or paths | `include/midigenesis/workspace/archive.h` | `exportArchive` | `tests/workspace_qt/test_workspace_archive.cpp::noSecretsOrPaths` | - |
| Workspace records never hold credentials | `include/midigenesis/workspace/store.h` | `credentials, API keys, account e-mail or personal paths` | `core.workspace_service_standalone` | - |
| Keys live in Credential Manager under one target | `include/midigenesis/qt/credentials.h` | `kClaudeCredentialTarget` | `tests/qt/test_credentials.cpp::roundTripAndDeleteInCredentialManager` | - |
| Invalid keys are refused before storing | `include/midigenesis/qt/credentials.h` | `validateApiKey` | `tests/qt/test_credentials.cpp::invalidKeyIsNeverStored` | - |
| Secrets are redacted from text | `include/midigenesis/qt/credentials.h` | `redactSecrets` | `tests/qt/test_credentials.cpp::redactionCoversKeysAndHeaders` | - |
| Key file: only path and e-mail persisted | `include/midigenesis/qt/keyfile.h` | `loadKeyFile` | `tests/qt/test_key_file.cpp::settingsPersistPathAndEmailOnly` | - |
| Key source precedence | `include/midigenesis/qt/keyfile.h` | `makeAccountCredentialSource` | `tests/qt/test_key_file.cpp::credentialSourcePrecedence` | - |
| Session audit records every exchange without text | `include/midigenesis/ai/audit.h` | `class RecordingProvider` | `tests/unit/test_audit.cpp::noTextWithoutTranscript` | - |
| Workspace audit is linked to the exact result | `include/midigenesis/workspace/provider_audit.h` | `class ProviderAuditLog` | `tests/workspace_qt/test_provider_audit_sqlite.cpp::auditSurvivesRestartAndLinksExactResult` | - |

## Reference: Provider privacy notice

Who receives your data when you use an AI provider in MidiGenesis, what the providers themselves say they keep,
and what MidiGenesis cannot know. Checked on 2026-11-30 against the providers' own pages (sources S414..S419 at the
end). Provider pages and terms change; re-check the linked pages before relying on them. This notice is
information, not legal advice. Research and audit trail: [provider privacy review](../lab/engineering/research/studio-research-notes.md#mg-495-provider-privacy-review) (MG-495).

### Before you enable a provider

- MidiGenesis makes no outbound connection before you accept. No provider is contacted until you configure one, assign it to a role and
  give your consent for that provider and model (see [provider operations](ai-composer.md#reference-provider-operations-budgets-resilience-local-servers-privacy-and-audit)).
- That consent covers later requests to the same provider and model, for this session or until you withdraw it (as you
  chose); there is no question before each request. No setting lets you see and approve every request. The tab **AI verbs**
  and **New song with AI** are different: they show the text and send only when you press **Send**. With the Claude API, the
  text can still change after that. A batch with Claude Code asks once.
- If the question itself changes with a new version, you are asked once more, also after "Always allow".
- Each provider is a separate recipient with its own terms. MidiGenesis makes no privacy promise on behalf of any
  provider and does not know how long a provider keeps a given request.
- Your song, history and decisions are saved by MidiGenesis on your computer; deleting provider data does not
  remove your music, and deleting music in MidiGenesis does not delete anything a provider already received.

### Claude (Anthropic API)

**Recipient:** Anthropic, through `api.anthropic.com` over HTTPS (port 443), under your own API key and your own
agreement with Anthropic. MidiGenesis is not a party to that agreement. As with any internet service, Anthropic
also sees connection metadata such as your IP address.

**What is sent:** with each request, once you have given consent: the instructions, your own words, the model name and
limits, and music from your song. How much music depends on the action; the tab **AI verbs** sends the whole song with its title,
track names, all notes and the comments in its chart text. A text over 400,000 bytes is refused, never cut.
See the table in [What is sent and what is not](#what-is-sent-and-what-is-not).
Text passes the redaction filter first: recognised file paths, e-mail addresses, key-like secrets and your Windows
user and computer names are replaced. The filter is pattern-based and can miss unusual formats. Your API key travels to `api.anthropic.com` in a request header (not in the body) and to no other host.

**What is never sent:** audio, MIDI or project files, your raw transcripts, the API key inside the request body, and
anything to a provider or model you did not give consent for.

**What the provider says:**
- Anthropic states that conversation content is not retained by default, except for the models it designates as Covered Models, which require 30-day retention (S414, checked 2026-11-30).
- Anthropic states that retained data is not used for training without your express permission (S414), and its Commercial Terms say it may not train models on customer content and that you keep rights to inputs and own outputs (S416).
- Anthropic states in its commercial retention article that API inputs and outputs are deleted from its backend within 30 days of receipt or generation, with exceptions for longer-lived services, other agreed terms, Usage Policy enforcement and legal requirements (S415).
- Anthropic says flagged inputs and outputs may be kept for up to 2 years whatever the arrangement (S414), and its commercial article says classification scores may be kept up to 7 years and feedback data 5 years (S415).
- Anthropic says that with structured outputs or strict tools, which MidiGenesis uses, the JSON schema (not your prompt) is cached for up to 24 hours since last use (S414).
- Anthropic calls its per-organization arrangement "Legacy zero data retention" and says it is available on request through its sales team and does not cover every feature or the Covered Models (S414).

**What MidiGenesis does not know:** which arrangement your Anthropic organization has, whether the model you chose
is a Covered Model at the time of the request, whether a request was flagged, and therefore how long Anthropic keeps
a given request: retention is unknown to MidiGenesis. The two Anthropic pages above word the default differently
(S414 versus S415); both are shown so you can judge.

**What you can do:** keep the provider off (the default); assign it only to the roles you want; do not use the tab **AI verbs**
for a song you do not want to share; clear **Let the AI use musical tools** so that roles cannot read your notes; check your organization's data retention
settings and contract with Anthropic; choose models with their retention requirements in mind; remove the key from
Windows Credential Manager when you stop using Claude.

### Local server on this computer (LM Studio and Qwen example)

**Recipient:** whatever program listens at the endpoint you configured, by default `http://127.0.0.1:1234/v1`
(the port used in LM Studio's examples), for example LM Studio serving `qwen/qwen3.8-27b`. In "local only" mode
MidiGenesis itself refuses every endpoint except loopback addresses and approved local-network profiles, but it cannot
verify which program answers on that address. "Local only" and "Offline" also stop Claude Code in the studio, because it sends
to Anthropic. Song batches that you start from the command line are stopped by neither "Local only"
nor "Offline".

**What is sent:** the same request content as for Claude (instructions, brief, redacted musical summary, schema),
over plain HTTP on the loopback interface; a server token only if you configured one.

**What is never sent:** audio, MIDI or project files, raw transcripts and your Anthropic key. A server on this computer
needs no consent: by default you are not asked before a request goes to it. Tick **Ask before contacting model servers
on this computer** in the Models panel to be asked.

**What the provider says:**
- LM Studio states that with downloaded models what you type in chats stays on the device, and that its local server works without internet (S417, checked 2026-11-30).
- LM Studio says the app itself makes network requests for model search and catalog details, model and runtime downloads, and update checks at launch on Windows (S417).
- LM Studio states that Serve on Local Network binds the server to a non-localhost address reachable by other devices, warns about that exposure and recommends authentication (S418).
- LM Studio documents server settings that let API clients use MCP servers, including remote ones for a request and servers from mcp.json that can expose file systems or private data (S419).

**What MidiGenesis does not know:** what the local server logs or keeps, whether it forwards requests to other
services (a proxy, plugins or MCP settings), and which model actually produced an answer. Local server retention
is unknown to MidiGenesis; it depends on that program and its settings.

**LM Studio's own prompt log:** LM Studio may keep its own log of your prompts and replies, controlled by the
`logSensitiveData` server setting in its `http-server-config.json`. A research measurement (arXiv 2609.18526,
Tables 10-11; one Ubuntu install of LM Studio 0.4.21, Windows not measured) found that setting on in the default
configuration, with prompts still readable from LM Studio's plain-text log days later. MidiGenesis's transcript,
redaction and deletion settings cover only MidiGenesis's own records; they do not cover that log. When you select or
detect the local server, the consent text, the detection result and the AI settings privacy summary repeat this
notice. MidiGenesis reads LM Studio's server settings file read-only (it never writes, creates or locks it) from
`%USERPROFILE%\.lmstudio\.internal\http-server-config.json`, or the older
`%USERPROFILE%\.cache\lm-studio\.internal\` location, and reports `logSensitiveData` as on or off; when the file is
missing, unreadable or not understood it reports the state as unknown. Set `MIDIGENESIS_LMSTUDIO_SERVER_CONFIG` to
another file to probe that one instead, or to an empty value to probe nothing.

**What you can do:** keep Serve on Local Network off unless you need it; enable the server's authentication when it
is reachable from other devices; leave MCP options off for the server MidiGenesis uses; review the server's own
logging settings, turn `logSensitiveData` off there if you do not want prompt text in LM Studio's log, and clear that log
in LM Studio when you delete work in MidiGenesis; use MidiGenesis "local only" mode to refuse remote endpoints, and turn
Claude Code off in AI settings as well if you use it.

### Approved server on another computer

**Recipient:** the host you approved in the endpoint allowlist (another computer on your network or an approved
compatible HTTPS endpoint) and whoever operates it. Requests leave this computer.

**What is sent:** the same request content as above; any token you configured for that server.

**What is never sent:** audio, MIDI or project files, raw transcripts, your Anthropic key, and anything before you gave
consent for that server and model.

**What the provider says:** for LM Studio on another machine, LM Studio states that a server served on the network is reachable by other devices and recommends authentication (S418). For any other server MidiGenesis has no provider statement; read its operator's terms.

**What MidiGenesis does not know:** that server's logging, retention and forwarding are unknown to MidiGenesis, as
is the network path between the computers.

**What you can do:** approve only hosts you control or trust; prefer HTTPS where offered; use a token; remove the
host from the allowlist when you stop using it.

### Offline native algorithms

With no provider configured, or for roles assigned to native algorithms, no provider receives any data: composition,
analysis and evaluation run inside MidiGenesis. MidiGenesis has no telemetry and no usage pings (see
[provider operations](ai-composer.md#reference-provider-operations-budgets-resilience-local-servers-privacy-and-audit)).

### Sources and check date

All pages were read on 2026-11-30 by read-only fetch; full entries are in the
[source register](../../tools/repo_check/data/research/source-register.md).

| ID | Page |
|---|---|
| S414 | Anthropic, API and data retention: <https://platform.claude.com/docs/en/manage-claude/api-and-data-retention> |
| S415 | Anthropic Privacy Center, commercial data retention article: <https://privacy.claude.com/en/articles/7996866-how-long-do-you-store-my-organization-s-data> |
| S416 | Anthropic, Commercial Terms of Service: <https://www.anthropic.com/legal/commercial-terms> |
| S417 | LM Studio, Offline Operation: <https://lmstudio.ai/docs/app/offline> |
| S418 | LM Studio, Serve on Local Network: <https://lmstudio.ai/docs/developer/core/server/serve-on-network> |
| S419 | LM Studio, Server Settings: <https://lmstudio.ai/docs/developer/core/server/settings> |
