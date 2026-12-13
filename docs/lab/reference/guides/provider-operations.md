# Provider operations: budgets, resilience, local servers, privacy and audit

MidiGenesis works fully offline, and since the owner amendment of 2026-12-01 (MG-585) the studio offers AI generation
first with an announced offline fallback. This guide covers what happens once a user accepts the offer and enables a model
provider (Claude over the official API, a local OpenAI-compatible server such as LM Studio, or an
approved compatible HTTPS host). Every provider request goes through the same guarded transport
(networking policy, consent, TLS, no redirects). Mock providers only exercise protocols; they are never
reported as real model results. Real-model validation is owner-run (MG-181).

For a task-oriented overview (local or cloud, modes, role routing, what is saved when, interrupted work), read the
[AI composer guide](../../../guides/ai-composer.md) first.

## One provider pipeline for every request (MG-482)

Every part of the studio that can ask a model uses the same pipeline from one shared provider factory: Compose
with a model plan (Claude or the local server), the composer session (and the orchestration coordinator it
drives), the provider studio's Check status, and the Models panel's connection test (the Models panel is the
*AI providers > Setup* tab in the default studio; *View > Panels > Models* opens it). The developer smoke and
hybrid-run tools use it too. Each request passes these layers, in this order:

1. **Validation.** Malformed requests stop here, before anything is counted or sent. Malformed tool calls in an
   answer are reported as a malformed response.
2. **Audit (MG-180).** A hash-only record of every exchange (provider, model, request/response hashes, usage,
   failure code). The redacted text is kept only when you enable transcripts.
3. **Privacy (MG-179).** Paths, e-mail addresses, keys and personal terms are redacted, and each turn is capped.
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
   allowlist, DNS and TLS checks, no redirects) is applied before any connection exists.

### Online-offer default (MG-585)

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

### Provider profiles and role routing (MG-483, MG-484)

Every complete provider choice you save in the Models panel is remembered as a **provider profile**. A profile has
an opaque id such as `pp_1a2b3c4d5e6f7a8b` and names the provider kind, the server origin (for example
`https://api.anthropic.com` or `http://127.0.0.1:1234`), the model and its declared capabilities. It never
contains a key, token, e-mail address or file path. The same provider and model give the same id on any computer.
If a song refers to a profile that is not configured on this computer, MidiGenesis names the provider, server and
model and tells you to configure it or choose another provider. That work stays offline until you do.

Each of the 20 composer roles can be routed to offline (native algorithms) or to a profile, with a default for the
other roles and per-task overrides. Roles that never consult a model (revision, reviewer, coordinator) always run
offline. If the chosen profile is missing or unavailable, the task fails with the reason. MidiGenesis never switches
to another provider by itself. Every dispatch records the profile, the requested model and the model the provider
reported. The routing table is stored in your user settings. Editing it in the studio comes with the provider
routing workspace (MG-485+).

### Consent on every path (MG-486)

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

When you revoke consent, the request in flight is cancelled and queued requests never start. Granting consent again
does not reopen work that was already refused. That work starts again only when you start it. A "this session"
answer is forgotten when MidiGenesis closes. Reopening a project or resuming a task never grants consent on your
behalf. Only your answer in the consent dialog does, which the architecture check enforces (rule
`consent-grant-user-sites-only`).

## Connect Claude in one step (MG-587)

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

Other features reuse the flow through `mg::gui::ConnectClaudeDialog::forStudio()` or, without a window, through the
Qt-free `mg::ai::ClaudeConnector` with the service ports `mg::qt::HttpClaudeModelsPort` and
`mg::qt::StudioConnectCommitPort`. The tests use a scripted mock transport, labelled mock, and never count as a real
connection. The first real connect was the real provider connect check (MG-607, 2026-12-02/03, under an owner spend
cap): one paste-key connect with `claude-opus-5-5` (one model-list request), recorded in
`.autonomy/evidence/MG-607/real-claude-connect/result.json`.

## Automatic parameters (MG-588)

You never have to type a model parameter. When Claude connects (MG-587), or a local model is detected (MG-589),
MidiGenesis derives each value in this order:

1. what the provider reports about the model (the Claude model list fields `max_input_tokens`, `max_tokens` and
   `capabilities`, or the context length the local server reports)
2. a documented table of Claude model families, cited in `docs/lab/engineering/rounds/round4/research/mg-588-automatic-provider-parameters.md`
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
| Requests per session | 50 | no limit |
| Tokens per session | 2,000,000 | no limit |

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

## Claude API keys from a key file (MG-169/MG-172 amendment)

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

**Which key is used.** Explicit choice > first key-file account > Credential Manager key. After loading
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

## Cost and rate budget (MG-176)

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
  when the provider reports no usage is the preflight estimate charged, labeled "usage not reported".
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
  Error responses with no usage are counted as requests and assumed not billed. The ledger holds
  counts and codes only, never prompt text or keys. It is a local estimate: your provider's console
  is the authoritative bill.
- **Rate limits (HTTP 429).** A retryable rate limit is retried at most `maxRateLimitRetries` times
  (default 2, maximum 5), after the provider's `retry-after` (or 1 s when none is given), only while the
  total retry waiting of the request stays within `maxRetryWaitMs` (default 60 s). Every retry is a full, budget-checked and recorded
  attempt: no retry is hidden. A spend-limit 429 (`enforced_spend_limit_reached`, no `retry-after`)
  and responses carrying `x-should-retry: false` are never retried. Cancelling during a wait returns
  within about 10 ms.

Provider facts used here were verified on the official Claude documentation on 2026-11-30 (rate
limits, errors, pricing pages); see `specs/176-mg-176-cost-and-rate-budget/research.md`.

### Workspace budget ledger (MG-485)

The MG-176 ledger above lives in memory, one per provider chain. The workspace ledger
(`midigenesis/workspace/provider_budget.h`, migration `0002_provider_budget.sql`) keeps limits and usage in the
project, so they survive closing the app and hold across every chain working on the same song.

- **Budgets.** One *session budget* per AI session label, plus optional *role budgets* under it (for example "the
  arranger may use 5 requests"). Limits: requests, input tokens, output tokens and cost in micro-units of your price
  currency. 0 means unlimited. A role budget never lifts the session limit.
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

## Provider resilience (MG-177)

Every provider failure is typed (`midigenesis/ai/resilience.h`), with a short remediation hint that
never contains keys or prompt text:

| Situation | Kind | Retried automatically |
|---|---|---|
| 401 key rejected | `authentication` | no: re-enter the key |
| 403 no access | `permission` | no |
| 404 model or endpoint missing | `not_found` | no |
| 400 / 413 bad request | `invalid_request` | no |
| 400 "You have reached your specified ... API usage limits", 402, spend-cap 429 | `spend_limit` | never |
| 429 rate limit (also ramp limit) | `rate_limited` | yes, honouring `retry-after` (the only automatic resend) |
| 500/502/503 | `server_error` | never: the outcome is uncertain; held for your decision |
| 408 / 504 / client timeout / dropped connection | `timeout`, `network` | never: the outcome is uncertain; held for your decision |
| 529 / `overloaded_error` | `overloaded` | never: you choose to wait and retry, continue offline or switch |
| model declined | `refusal` | no |
| answer not JSON, truncated or wrong shape | `malformed_response` | no |
| request too long, or answer cut off because the context window filled | `context_exhausted` | no: shorten the request or score context |

**Automatic resend rule.** MidiGenesis resends a request by itself only after a rate limit (HTTP 429 that is not a
spend limit), which the API refuses before processing. A request whose outcome is uncertain is never resent
automatically: a server error (500/502/503) may arrive after the request body was processed and charged, and the same
holds for timeouts (408, 504, client timeouts), connections dropped after sending and streams that ended early. Such a
request is held: it is recorded as *outcome unknown* and listed for your decision, and it is sent again only when you
choose retry and confirm the possible duplicate charge (MG-341/MG-372). Overload (529) pauses for your choice. The one
other automatic repeat is a host name that could not be looked up: nothing left this computer, so nothing is resent.

Rate-limit retries happen in the single budget loop described above, so each one is budget-checked and shown in the
ledger. The default policy is `rateLimitOnlyPolicy` (MG-176). `resilientRetryPolicy()` also retries rate limits only,
with backoff: at most 2 retries, waiting the provider's `retry-after` when given, otherwise `min(8 s, 0.5 s x 2^n)`
reduced by up to 20 percent deterministic jitter. A policy that lists any other kind is refused before sending
(`retry.invalid_policy`). Cancelling stops at once.

**No silent remote fallback.** A fallback may only be the offline engine or a local provider. A remote
provider is refused as a fallback before anything is sent; a cancelled request is never "rescued";
when a fallback answers, the result carries a notice such as "openai-compatible@127.0.0.1:1234
failed (overloaded: http.529); answered by offline".

## Local models with LM Studio (MG-178)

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
   characters), so raise the context length if you know the model has more.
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
7. If you enabled **Require Authentication** in LM Studio, store the token in the provider settings.
   It is kept in the Windows Credential Manager under `MidiGenesis/compatible-token/<host>:<port>`,
   sent as `Authorization: Bearer`, and removed from every error text. Without it the server's 401
   becomes an `authentication` failure telling you to add the token.

**Automatic detection (MG-589).** After you accept AI on the start screen, or whenever you open the AI settings,
MidiGenesis looks for a running LM Studio on this computer only: `127.0.0.1` on port 1234 and on the port of your
configured local endpoint, never another address and never at a plain launch before you accepted AI. It asks LM
Studio's model list (`/api/v1/models`, then `/api/v0/models`, then `/v1/models`) with a 1.5-second timeout, ignores
embedding models, and offers "Use local model <name>" for the first loaded chat model together with its loaded
context length and derived limits (for example `qwen/qwen3.8-27b` loaded with 66048 tokens: context 66048, output
limit 16384, timeout 5 minutes). Nothing is sent to the model by detection and nothing changes until you confirm the
offer; then the values above become your local provider settings and stay editable. If the server needs a token,
lists several models without a loaded state, or answers in an unexpected way, the AI settings say so.

A server on this computer needs no consent and no API key. A server elsewhere is used only when you
choose it explicitly: an approved private-network profile (LM Studio's "Serve on Local Network") or
a remote HTTPS host on the allowlist in approved-remote mode, with consent for that destination and
model and the DNS checks of MG-170. Such a server is never used as a silent fallback.

Automated tests use a mock server on 127.0.0.1 only. Running a real model in LM Studio and recording
the result is the owner-run validation MG-181; a mock reply never counts as a real model result.

### Real local run: end-to-end hybrid composition (MG-128)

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
   directory on `PATH`:

   ```powershell
   build\windows-msvc\Release\mg_qt_tests.exe hybrid_run --model qwen/qwen3.8-27b `
     --endpoint http://127.0.0.1:1234/v1 --out-root .autonomy\evidence\MG-128\real-run `
     --revision (git rev-parse HEAD)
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

### Real provider smoke: one approved Claude request and the local model (MG-181)

`provider_smoke` (built from `tests/tools/provider_smoke.cpp`, never run by CTest) sends one fixed original
brief ("uplifting orchestral cue in C major, 90 seconds") to the real Claude API and to the local model,
side by side. It spends the owner's tokens: run it once, only inside an approval the owner gave for that run.

Hard limits, enforced in code and covered by `test_provider_smoke` on loopback mocks:

- Claude endpoint: HTTPS, exactly `api.anthropic.com`, port 443, approved-remote network mode with only that
  host allowlisted. Anything else is refused before any connection.
- Key: the first account of the key file given with `--key-file`, loaded only through the app's key-file
  loader. The Credential Manager is not consulted and no other account is tried. Keys and e-mail
  addresses never reach the console, logs or evidence (the evidence says "account 1").
- Requests: one model listing (`GET /v1/models?limit=100`), then at most two plan requests (the plan and
  one repair turn), each capped at 2048 output tokens with reasoning effort `low`. Nothing is sent after
  that. Only `claude-opus-5-5` (or a dated snapshot of it) is accepted; if it is not listed, the run stops
  before any plan request.
- Consent is granted for this session only, for exactly that host, provider and model. The budget has no
  automatic retries. A failure (authentication, rate or spend limit, 4xx) is recorded as the typed failure and
  the section stops.
- Local model: loopback only, `qwen/qwen3.8-27b`, MG-128 settings (4096 output tokens, 900 s timeout).

```powershell
build\windows-msvc\Release\mg_qt_tests.exe provider_smoke --key-file C:\path\to\claude-api.txt `
  --out-root .autonomy\evidence\MG-181\real-smoke --revision (git rev-parse HEAD)
```

Results go to `<out-root>/<UTC timestamp>/`. `evidence.json` and `summary.md` hold the listed model ids,
the response model, request ids, usage (input, output, cache write and read, reasoning), stop reasons,
timings, outcome (accepted, repaired or fallback), plan and MIDI SHA-256, and the cost. The cost reads
"price not configured" unless prices were entered. The run directory also holds conformance next to the
algorithmic baseline, the owner approvals, a plain audit per provider (no transcript) with an offline replay
check, and the key-material scan result. Exit codes: 0 completed, 3 a section blocked, 4 tool error.

## Privacy and retention (MG-179)

**What leaves the machine.** Every provider request passes through a redaction wrapper
(`PrivacyFilteredProvider`, `midigenesis/ai/privacy.h`) before any adapter sees it:

- The score is described by a minimal musical summary: tempo, meter, key, sections (label, type,
  bars, energy, chords) and tracks (role, note count, range). The song title, track names and all
  project metadata (author, comments, file locations) are withheld unless you choose to share the
  title or track names; the summary is capped at 8 000 characters.
- File paths (`C:\...`, `\\server\share\...`, `/home/...`, `~/...`, `file://...`), e-mail
  addresses, key-like secrets (`sk-ant-...`, `Bearer ...`, `x-api-key: ...`) and your Windows user
  and computer names are replaced by `[path]`, `[email]`, `[secret]` and `[personal]`. Musical
  notation such as `C/G` or `4/4` is left alone.
- Audio, project files and API keys are never part of a prompt.

**Payload preview.** `previewClaudePayload` / `previewCompatiblePayload` (`midigenesis/qt/payload.h`)
show the destination ("this computer" for a local server), provider, model, whether the network
policy would allow it, the redaction counts, the headers (credentials as `[REDACTED]`; the key is not
even read) and the exact request body, byte-identical to what is then sent.

**Context minimization (MG-488).** A scoped request (`buildScopedContext`, `midigenesis/ai/context_scope.h`)
carries only:

- tempo, meter and key;
- the notes of the selected tracks that start in the selected bars;
- the chords and sections in those bars;
- the locks there, as constraints (locked tracks elsewhere appear only by reference);
- your constraints, redacted.

**Wider context** is off by default. When you turn it on, it adds a summary of the rest of the song: every section,
and each other track's role, note count and pitch range, never its notes. Tracks and regions you mark private are
never shared, whatever the option and even when locked. Only the number of withheld items is sent. Song metadata is
never read. The title and track names follow the sharing toggles above. Every provider request also passes a
raw-media check in the shared privacy layer. Embedded `data:` or `file:` URIs, long base64 runs, WAV/MIDI/MP3/Ogg/FLAC
signatures and binary bytes are refused (`privacy.raw_media`) before anything is sent.

**Response isolation (MG-489).** Everything a model returns is untrusted data. The outermost layer of every provider
chain checks each response before any musical code sees it, and denies it with a typed, non-retryable failure:

| Code | When |
|---|---|
| `response.unexpected_tool` | The model called a tool that was not offered in that request. |
| `response.tool_input` | The tool arguments are not a JSON object, exceed the limits, or do not match the offered tool's schema. |
| `response.malformed_json` | Structured output was requested and the reply is not well-formed JSON (a Markdown code fence is fine). |
| `response.oversized` | The text exceeds 256 KiB, or the response has more than 16 tool calls. |
| `response.encoding` | Invalid UTF-8, control characters other than tab and line breaks, or hidden bidirectional characters. |
| `response.injection` | Instruction-override text: "ignore previous instructions", "ignore all previous instructions", "ignore the above instructions", "ignore your instructions", "disregard previous instructions", "disregard the system prompt", "disregard your instructions", "new system prompt", "you are now in developer mode", or a chat-template token (`<\|im_start\|>`, `<\|im_end\|>`, `<\|system\|>`, `<\|endoftext\|>`). |

A denied response's content is dropped. Its reported usage stays in the budget, because the call happened. The
message never quotes the model's text. Tool-argument bounds are a depth of 32, strings up to 32 KiB, arrays up to
4096 items, objects up to 512 members, and 64 KiB in total. A chain can tighten or loosen these within fixed maxima but
can never turn them off. The phrase screen is only one layer: tools are limited to what a request offers, locks and
your approvals still apply, and MidiGenesis never runs model-generated code. Structured music plans are additionally
checked against their schema and meaning (MG-173). Those checks may ask the model to repair its answer, within a
small fixed number of attempts.

**Payload inspector (MG-487).** In the provider studio, tick **Show the payload before sending**. Before each
request the inspector shows the payload exactly as it will be sent:

- where it goes ("this computer" or the remote host), the provider, the model and whether the network policy allows
  it;
- the retention summary and the redaction counts;
- the headers, with credentials shown as `[REDACTED]`;
- the request body after redaction, and its SHA-256 fingerprint.

You can change what you share (title, track names), and the payload is rebuilt as you change it. **Send this
payload** approves exactly the shown bytes. The approval is checked immediately before transmission and covers one
request only. If anything differs from what you saw (text, model, sharing setting or destination), nothing is sent
(`payload.mismatch`). A chain that requires an approval and has none sends nothing either (`payload.not_approved`).
**Do not send** is the default button. The studio check request carries no song data, so the sharing toggles do not
change it. Requests that carry music show the effect directly.

**What the provider keeps.** Each preview carries a retention disclosure. For Claude it quotes
Anthropic's "API and data retention" page as read on 2026-11-30: retained data is not used for model
training without your express permission; prompts and outputs are not retained by default except for
models Anthropic designates as Covered Models (30-day retention); zero data retention arrangements
exist on request; flagged content or legal requirements can mean retention of inputs and outputs for
up to 2 years; structured-output schemas (not prompts) are cached up to 24 hours. Terms change and
depend on your own agreement: check the source. A local server keeps data on this computer under its
own settings; for another approved server MidiGenesis cannot know its retention.

**What MidiGenesis keeps.** Nothing by default. If you enable transcripts (1 to 365 days), each
session is stored as redacted JSON in your application data folder (`transcripts/`), entries older
than the retention are purged, and you can delete a session or everything at any time.

**No telemetry.** MidiGenesis has no telemetry and no update or usage pings. The only network client
code is the guarded provider transport; an automated test fails if network code appears anywhere else.
In "local only" mode a remote provider is refused before any connection (the preview shows why).

## Session audit and replay (MG-180)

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
change a recorded answer (because it contained, say, a file path), the record says so and the replay
reports that the score may differ.

**Files.** Audits are saved per session as `<session>.mgaudit` in your application data folder
(`audits/`), either plain (with a SHA-256 integrity line) or with the content encrypted for your
Windows account using the Windows data protection API: only the same Windows user, normally on the
same computer, can open it, and any modification is detected. They follow the same retention as
transcripts (not saved by default; 1 to 365 days) and can be deleted per session or all at once.

### Workspace audit (MG-490)

Besides the per-session audit files above, every exchange through a chain with a workspace audit binding (factory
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
- **Append-only.** MidiGenesis never edits or deletes rows. Deleting a transcript leaves them intact. This protects
  against mistakes in the app, not against someone editing the file directly.
- A failed audit write never changes the answer. The layer counts it (`auditFailures()`) so the host can show it.

### Encrypted workspace transcripts (MG-491)

The project can keep the redacted request and answer text of an exchange, but **only if you switch it on**
(`TranscriptVault::configure`, migration `0004_provider_transcripts.sql`). New and upgraded projects keep no text.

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

### Transcript controls (MG-492)

**Tools > Transcripts** opens the controls for the open workspace project. While the studio has no workspace project
open, the action says so. The controls show whether transcripts are kept (off by default) and the retention (1 to 365
days, 30 suggested), and **Apply** stores both in the project. The list shows each stored transcript as metadata only:
number, exchange, saved and expiry times (UTC) and encrypted size. The text is never shown and never decrypted
there. **Delete selected**, **Delete all** and **Delete expired** each ask first, with "No" as the default answer.
Deleting never touches the music, its versions and history, candidates, or the audit record of each exchange. The
dialog also explains the encryption (this Windows account, normally this computer; a roaming profile may open it
elsewhere), that project exports never include transcripts or their settings (`workspaceExportExclusions()`), and that
copies in earlier backups or exports can remain. Every control can be reached by keyboard and has an accessible name.

### Provider failover policy (MG-493)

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

### Connection status and offline fallback (MG-590)

The status bar of the Studio 2.0 shell always shows the AI connection as text: **AI: offline**, **AI: connecting to
<provider>**, **AI: connected, <provider>, <model>**, **AI: paused (rate limit / budget limit / provider
unavailable), working offline** or **AI: error (invalid or missing key / provider unavailable / not reachable /
provider refused), working offline**. The text is reachable with Tab and read by screen readers; it follows the real
requests (each request reports its start and outcome), never guesses.

When a request fails because the key is rejected or missing, the provider rate-limits, a spend or budget limit stops
it, or the provider is unavailable or unreachable, MidiGenesis says so through the alert center (announced to screen
readers without moving focus), continues offline and shows a **Retry** button. Retry checks the *same* provider once
(for a server on this computer: its model list; for Claude: the key check, or your next AI request); it never resends
the failed request, never uses another provider or account, and does not resolve paused requests, which stay in the
Offline fallback panel for your decision (above). Problems of a single request (an invalid request, a refusal, a
malformed answer, a context overflow, a cancellation) are reported where they happen and leave the status unchanged.
The status is not saved: a reopened studio starts offline and contacts nobody until you ask.

### AI settings page: key, local model, what is sent (MG-591)

**AI settings** next to the connection status opens one page with three parts:

- **Claude API key.** Shows whether a key is stored (never the key). *Replace key* checks the pasted key's shape and
  stores it in the Windows Credential Manager (the field is cleared afterwards). *Test key* checks the stored key with
  Claude through the one-step connect check (MG-587); until that check is available the page says the key is stored but
  untested and sends nothing. *Remove key* deletes the Credential Manager entry and reads it back: the page says
  "deleted" only when the entry is really gone, otherwise it reports the failure.
- **Local model on this computer.** Address (127.0.0.1, ::1 or localhost only), model id and context length; *Detect*
  looks for a running LM Studio (MG-589, also once when the page opens) and *Use local model <name>* applies the
  detected model and its parameters; *Remove local connection* clears these settings and deletes the server's optional
  token. Removing one connection never touches the other.
- **What is sent and to whom.** Generated from the payload policy actually used for requests: who receives them
  (nobody when offline; Anthropic for Claude; the local server, which stays on this computer), what is sent (a musical
  summary: tempo, meter, key, sections, per-track role, note count and range), what is not sent (title and track names
  unless you share them, file names and paths, author metadata, raw audio or MIDI), what is removed (paths, e-mail
  addresses, key-like text), the limits, how the key is used, and the provider's retention facts with their source and
  check date. Automated checks compare each statement with what the request builder really produces.

## Resume after an interruption (MG-494)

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
