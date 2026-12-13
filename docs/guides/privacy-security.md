# Privacy and security guide

This guide covers what happens to your music and your words when you use a model provider, what MidiGenesis keeps,
what a project archive contains, and how API keys are handled.

MidiGenesis does not promise how long anyone keeps anything. It tells you what it stores itself, what it deletes when
you ask, and where copies can remain. What a provider keeps is the provider's own statement (see
[What providers say they keep](#what-providers-say-they-keep)).

## Provider data flow

The studio offers AI generation first and falls back to offline. The safeguards:

- **Nothing before you accept.** The studio opens no outbound connection before you accept the AI offer in this
  session for a named provider. A stored earlier "yes" (setting `ai/onlineOffer/choice`, values `undecided`, `ai`,
  `offline`, holding no provider name, key or prompt text) only preselects AI; reopening the studio never contacts a
  provider by itself. The built studio is checked with `mg_repo_check offline-probe pre-acceptance`, which passes only
  with zero outbound connections before you accept.
- **Cloud consent recorded.** Claude and servers on other computers also need your recorded consent for that
  destination and model.
- **The offline fallback is always announced.** Declining, a failed connection, a refused request, revoked consent or
  a refused provider switch moves the studio to offline composing with a message naming the reason; it never goes
  offline silently.
- **No automatic provider switch.** Only you switch provider, with the new provider's consent.
- **No automatic resend of uncertain requests.** Only a rate limit (refused before processing) is retried
  automatically. Server errors, timeouts and dropped connections may already have been processed and charged: such a
  request is held as *outcome unknown* and sent again only when you retry and confirm the possible duplicate charge.

Each request then passes these layers, outermost first:

1. **Validation.** Malformed requests stop before anything is counted or sent.
2. **Audit.** A hash-only record of the exchange.
3. **Privacy.** Paths, e-mail addresses, keys and your Windows user and computer names become placeholders. Embedded
   raw media (audio or MIDI bytes, `data:` and `file:` URIs, long base64 runs) is refused.
4. **Budget.** Limits are checked, and the worst case reserved, before sending.
5. **Consent.** Revoking cancels the request in flight and queued ones.
6. **Account failover.** Only for Claude key-file accounts, and only when a key is rejected.
7. **Guarded transport.** Allowlist, TLS and no redirects, applied before any connection exists.

With **Show the payload before sending** in the provider studio you see the exact bytes; if anything differs at the
moment of sending, nothing is sent. Everything a model returns is untrusted: answers that call a tool not offered,
contain instruction-override text, or are malformed or oversized are dropped. Locks and your approvals still apply.

## What is sent and what is not

**Sent:** the role's instructions, your brief or constraints (redacted), and a minimal musical context: tempo, meter
and key, the notes of the selected tracks in the selected bars, the chords and sections there, and locks as
constraints. With a role's tools, also the tool definitions and results.

**Not sent:** API keys (only in the request header), audio, project files, file paths, e-mail addresses, the song
title, track names and project metadata (unless you share them), tracks and regions you mark private, and the rest of
the song unless you turn on wider context, which adds summaries, never notes.

| Where | What is kept | Who controls it |
|---|---|---|
| Your workspace project | Musical work, candidates, decisions, budget and audit rows; transcript text only if switched on, encrypted | You |
| Your application data folder | Older per-session audit and transcript files (not saved by default) | You |
| A local model server | Whatever the server's settings keep | You, through the server's settings |
| Anthropic (Claude) | Whatever Anthropic's terms say | Anthropic and your agreement with it |
| An approved server on another computer | Unknown to MidiGenesis | That server's operator |

## What providers say they keep

- **Claude.** Requests go to Anthropic at `api.anthropic.com` under your own key and agreement. Anthropic states that
  API inputs and outputs are deleted within 30 days, with exceptions such as flagged content (kept up to 2 years)
  and legal requirements, and its terms say it may not train models on customer content. MidiGenesis cannot know your
  organization's arrangement, so retention of a given request is unknown to it.
- **Local server (LM Studio).** Requests go to the server on this computer, but LM Studio may keep its own log of prompts and
  replies (its `logSensitiveData` setting). MidiGenesis's settings do not cover that log; the consent text and the
  privacy summary show whether the setting reads as on, off or unknown.
- **Another computer.** Its logging, retention and forwarding are unknown to MidiGenesis.

Sources, quotes and what you can do for each recipient: [provider privacy notice](../lab/reference/guides/provider-privacy-notice.md).

## Transcripts and retention

Both transcript mechanisms are **off by default**.

**Workspace transcripts** (Tools > Transcripts):

- Switched on, the project keeps the redacted request and answer text of each exchange for 1 to 365 days (30
  suggested). Each transcript's expiry is fixed when it is saved.
- Text is encrypted with the Windows data protection API for your Windows account. If encryption is unavailable,
  nothing is saved; there is no plaintext path.
- The list shows metadata only and never decrypts. **Delete selected**, **Delete all** and **Delete expired** ask
  first. Deleting overwrites the ciphertext and never touches the music, versions, candidates, history or audit.

**Older per-session files** (provider studio): redacted or encrypted files in your application data folder, kept 1 to
365 days when enabled; you can delete one session or all.

**What deletion cannot reach:** backups or archives you made with transcripts included, files you copied, database
journal pages not yet checkpointed, and anything a provider or LM Studio keeps under its own rules.

## Archives, backups and exports

- A **portable archive** (`.mgarchive`) carries no transcripts by default. A **protected** archive keeps transcripts
  as ciphertext that opens only for the same Windows account.
- **Backups** exclude transcripts unless you include them. **Project exports** never include them.
- Archives and backups hold no API keys, account e-mail addresses or personal paths; the workspace stores only opaque
  provider profile ids.
- An archive is written to a temporary name, verified, then renamed; an existing file is never replaced.

## Credentials

- **Credential Manager.** A Claude API key is stored in the Windows Credential Manager entry
  `MidiGenesis/claude-api-key`, for this Windows user on this computer. Invalid keys are refused and not echoed.
- **Key file (opt-in).** A plain-text key file with one account per block. Keep it out of git; only its path and the
  chosen account's e-mail are saved in settings.
- **Which key is used:** your explicit choice, then the first key-file account, then the Credential Manager key.
- **Masked and redacted.** Keys show as `sk-ant-…` plus the last four characters and are replaced by a placeholder in
  diagnostics, audit records and transcripts.
- **Never in projects.** Keys are never written to projects, exports, archives, logs or settings.

## Audit records

Every exchange through a project adds one row: provider, model, profile id, mock flag, SHA-256 fingerprints of the
request and response, tool names, usage, outcome and failure code. Rows never hold prompts, answers, tool arguments,
keys, e-mail addresses or paths. MidiGenesis never edits or deletes audit rows.

## Recorded fields

The session audit and the developer wire log store hashes, identities, counts, timings and outcomes by default. Prompt
and answer text is stored only when you switch transcripts on, and then redacted. The lists below are the exact JSON
fields written, checked against the code.

| List | Fields | Stored |
|---|---|---|
| `kAuditRecordFields` | `seq`, `provider`, `provider_kind`, `mock`, `model`, `schema_hash`, `request_hash`, `response_hash`, `tools`, `stop_reason`, `stop_reason_raw`, `latency_ms`, `failure_code`, `failure_kind`, `failure_status`, `request_id`, `usage`, `selection`, `pinned_model`, `pin_held`, `capability_probe`, `provider_class`, `runtime`, `weight_format`, `quantisation`, `capability_fingerprint` | Every session audit record, by default. Hashes are SHA-256 fingerprints; `tools` holds tool names only; `request_id` is secret-redacted; `latency_ms` is the measured time of the provider call and is left out for older (format 1) audits, where it is unknown. `selection` says why the run's model was chosen (`pinned`, `newest`, `best_available` or `none`), `pinned_model` is the pinned id, `pin_held` is false only when a pinned run requested or was served another model (such a request is refused before it is sent), and `capability_probe` is always `not_probed`: MidiGenesis sends no probe request. `provider_class` is `mock`, `replay`, `local`, `cloud` or `offline`; `runtime`, `weight_format` and `quantisation` are the local-model configuration the run declared (redacted, at most 64 characters) on `local` records, `unknown` when a local run declared none and `not_applicable` for every other class; they are never probed. `capability_fingerprint` is `mg.capfp/1:` and the SHA-256 of the provider's and model's capability facts the request was checked against (`none` for the offline provider, `unknown` in older audits); a request asking for a setting those facts mark unsupported or unknown is refused before it is sent (`capability.unsupported`, `capability.unknown`). `studio audit export` writes a content-free JSON-lines copy (counts, codes and identities only; see [the studio command line](../cli/README.md)). |
| `kAuditRecordOptionalFields` | `requested_model`, `previous_capability_fingerprint` | Session audit record, only when they apply: `requested_model` when the provider served a different model id than the one requested or pinned (the requested id, kept beside the served `model`); `previous_capability_fingerprint` on a `capability.changed` refusal, the run's first provider-and-model fingerprint (then `capability_fingerprint` holds the changed one, also without the tool schemas). |
| `kAuditTranscriptFields` | `request`, `response_text`, `tool_calls`, `stop_reason`, `usage`, `redaction_altered` | Only with transcripts switched on, inside a `transcript` object of the record: the redacted request and answer text, tool calls with their arguments, and whether redaction changed the answer. |
| `kWireDispatchFields` | `event`, `id`, `target`, `provider`, `model`, `max_tokens`, `input_upper_estimate`, `tools_offered`, `turns`, `system_chars`, `worst_usd`, `utc` | Developer wire log of the real-provider validation tool, one line before each call. Counts only, no text. |
| `kWireDispatchOptionalFields` | `budget_profile_sha256`, `role` | Wire log dispatch line, only when they apply: with a budget profile (`--budget-profile`) the SHA-256 of the profile file, so a reader can tell which limits the request ran under (the owner quote of a share opening never appears); `role` is the role label of the request (`plan` for an AI song's plan calls), a local label that is never sent. |
| `kWireResultFields` | `event`, `id`, `target`, `ok`, `request_id`, `response_model`, `stop_reason`, `usage_reported`, `input_tokens`, `output_tokens`, `cache_creation_tokens`, `cache_read_tokens`, `reasoning_tokens`, `tool_calls`, `wall_ms`, `charged_usd`, `max_tokens`, `utc` | Wire log, one line after each call. `wall_ms` is the measured time of the call; `max_tokens` is the output limit granted to the call. |
| `kWireResultOptionalFields` | `tool_names`, `window`, `failure_code`, `failure_kind`, `failure_message`, `http_status`, `failed_before_sending`, `role` | Wire log result line, only when they apply: tool names (no arguments), the window task label, for a failure its code, kind, a secret-redacted message of at most 400 characters and the HTTP status, and the request's role label (as on the dispatch line). |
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

## Limitations

- MidiGenesis cannot see what a local server forwards or what a provider keeps.
- Audit rows protect against mistakes in the app, not against direct editing of the project file.
- Secure delete covers the database file; copies made outside MidiGenesis, and the drive's own handling of
  overwritten blocks, are outside its control.

More detail: [provider operations](../lab/reference/guides/provider-operations.md) and the
[full privacy and security reference](../lab/reference/guides/privacy-security.md).
