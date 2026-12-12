# MG-495 Provider privacy review

Round 3 research note. Access date for every source: 2026-11-30 (one read-only fetch each; no request to any
provider). User-facing result: [provider privacy notice](../../../../reference/guides/provider-privacy-notice.md). Validate with
`mg_repo_check provider-privacy` (CTest `governance.provider_privacy`; negative self-test
`governance.provider_privacy_negative`).

## Scope and non-goals

Scope: verify the current Anthropic API retention documentation and commercial terms and the documented behaviour of
the LM Studio local server used for local Qwen; disclose the actual data recipients per provider kind and what
remains unknown; write a provider-specific notice and a checker that refuses blanket privacy or retention claims.

Non-goals: no change to provider code, consent flow or the in-app retention text; no traffic capture or other
measurement of provider behaviour; no legal advice; no claim that any provider configuration is private.

## Divergence

MG-495 normally follows MG-494. The lead moved it forward on 2026-11-30 as documentation and a notice only, because
another agent is changing provider code (MG-482..MG-484) at the same time. No code was changed here; every
discrepancy with code or existing guides is a follow-up for its owning feature (table below). Downstream features
that change provider paths must re-run the checker and update the notice.

## Sources

| ID | Source | Verified | Limitations |
|---|---|---|---|
| S414 | Anthropic, API and data retention (platform.claude.com) | full page read | living page; contract prevails; arrangement of a given organization unknown |
| S415 | Anthropic Privacy Center, commercial data retention article (updated July 1, 2026) | full article read | default wording differs from S414 |
| S416 | Anthropic Commercial Terms of Service | sections B, C, E read | DPA not read; user's own agreement may differ |
| S417 | LM Studio, Offline Operation | full page read | vendor statement, not traffic-verified |
| S418 | LM Studio, Serve on Local Network (and server overview page) | full page read | default bind and port not stated explicitly |
| S419 | LM Studio, Server Settings | full page read | no statement on request logging or retention |

S414 supersedes the earlier reading registered as S072 (MG-179) for Round 3 purposes; S072 stays as historical
evidence. Full register entries: [source-register.md](../../../../../../tools/repo_check/data/research/source-register.md).

## Method

1. Fetched each page once (read-only) and paraphrased the statements relevant to data recipients, retention,
   training use, exposure and forwarding, with section locators.
2. Read the current provider code read-only to list what MidiGenesis sends: `src/qt/claude.cpp` posts to
   `/v1/messages` on `api.anthropic.com` with the model, messages, tool definitions (optionally strict) and an
   optional JSON-schema output format; `src/qt/localserver.cpp` defaults to `http://127.0.0.1:1234/v1`;
   `src/qt/netpolicy.cpp` allowlists `api.anthropic.com:443` and, in local-only mode, loopback plus approved
   local-network profiles; `src/ai/privacy.cpp` holds the redaction filter and the in-app retention disclosure.
3. Compared the in-app disclosure and the existing guides (`docs/guides/provider-operations.md`,
   `docs/guides/api-mcp-setup.md`) with the sources and listed every difference as a follow-up.
4. Wrote the notice so that every provider fact is an attributed provider statement with a source ID on the same
   line, and every unknown is named as unknown.

## Data recipients

| Provider | Recipient | Content sent | Retention as the provider states it | Retention known to MidiGenesis |
|---|---|---|---|---|
| Claude (Anthropic API) | Anthropic via api.anthropic.com (HTTPS 443), under the user's key and agreement; connection metadata such as IP address | instructions, brief, redacted minimal musical summary, schema and tool definitions, model name; key in a header | S414: content not kept by default except Covered Models (30 days); schemas up to 24 h; flagged up to 2 years. S415: API inputs/outputs deleted within 30 days, with exceptions; classification scores up to 7 years; feedback 5 years | unknown (depends on the organization's arrangement, model and flags) |
| Local server on this computer | whatever program listens at the configured loopback endpoint (default 127.0.0.1:1234, e.g. LM Studio) | same content over loopback HTTP; optional server token | LM Studio describes local chats and an offline-capable server (S417); no statement on server request logs (S419) | unknown (program, logging, MCP or proxy forwarding) |
| Approved server on another computer | the approved host and its operator; data leaves this computer | same content; optional token | for LM Studio on a network: exposure warning, authentication recommended (S418); other servers: no statement | unknown |
| Offline native algorithms | none | nothing | not applicable | not applicable (no provider) |

## Findings

1. The Anthropic retention page has changed since the MG-179 reading: it now names Covered Models (30-day retention
   required), distinguishes Legacy ZDR from a beta Enterprise Frontier Safeguards offering, and lists more stateful
   features outside ZDR (S414). MidiGenesis uses only `/v1/messages` features; none of the stateful features
   (Batch, Files API, code execution, MCP connector) are used.
2. Anthropic's two pages word the default differently: S414 says conversation content is not retained by default
   (Covered Models excepted) while S415 says API inputs and outputs are deleted within 30 days. Both are disclosed;
   effective retention per request is unknown to MidiGenesis.
3. S415 adds retention periods absent from the in-app disclosure: classification scores up to 7 years and feedback
   data 5 years.
4. MidiGenesis uses structured outputs and strict tools, so the schema caching statement (up to 24 hours, S414)
   applies; schemas contain no user text in current code, but future schema changes must keep it that way.
5. The in-app local summary in `src/ai/privacy.cpp` describes loopback requests with stays-local wording, which is
   stronger than documented behaviour: LM Studio settings can route requests to MCP servers, including remote ones
   (S419), a different program or proxy may listen on the port, and Serve on Local Network exposes the server (S418).
6. `docs/guides/provider-operations.md` paraphrases the Anthropic ZDR arrangement on a line without a source ID
   (attributed in the surrounding paragraph), and states a hybrid_run reasoning-text storage rule that is a
   MidiGenesis tool fact; neither is a provider claim, but both should be re-worded with explicit attribution or
   scope by the privacy guide feature. `docs/guides/api-mcp-setup.md` has no blanket wording.
7. The new notice is not yet linked from the app or the provider operations guide.

## Follow-ups

| ID | Discrepancy | Location | Owner | Status |
|---|---|---|---|---|
| F1 | In-app Claude disclosure lacks the S415 30-day statement, the 7-year and 5-year periods, and the new check date | src/ai/privacy.cpp `retentionDisclosure` | MG-487 | not changed in MG-495 |
| F2 | In-app local summary uses stays-local wording; replace with "goes to the program at this address; its retention is unknown" and mention forwarding settings | src/ai/privacy.cpp `retentionDisclosure` | MG-487 | not changed in MG-495 |
| F3 | Consent dialog should link the provider privacy notice for the provider being approved | consent gate UI | MG-486 | not changed in MG-495 |
| F4 | Add source IDs or scope to the ZDR paraphrase and the hybrid_run reasoning-text sentence | docs/guides/provider-operations.md | MG-576 | not changed in MG-495 |
| F5 | Link the notice from the provider operations and API/MCP setup guides | docs/guides/provider-operations.md, docs/guides/api-mcp-setup.md | MG-576 | not changed in MG-495 |
| F6 | Show a model's retention requirement (Covered Model) when it is chosen for a role, labelled as Anthropic's statement | provider profile and role routing | MG-483 | not changed in MG-495 |
| F7 | Re-verify S414..S419 and re-run this checker at the provider integration gate | docs and checker | MG-496 | not changed in MG-495 |

## Forbidden claims

The checker rejects these phrases in the notice and in this review (outside this section) unless the same line
cites a register source for MG-495 and attributes the words to the provider: "zero retention", "zero data
retention", "never stored", "never retained", "never logged", "never kept", "never saved", "fully private",
"completely private", "100% private", "totally private", "entirely private", "private by design", "guaranteed
privacy", "no data leaves", "nothing leaves", "never leaves", "nothing is stored", "nothing is retained", "stays on
this computer", "stays local", "stays on the device", "not used for training" (and close variants listed in
`mg_repo_check provider-privacy`). MidiGenesis itself makes none of these claims about any provider.

## Limitations

- All provider facts are the providers' own documentation on 2026-11-30; none was verified by observing provider
  systems or network traffic, and pages change without notice.
- The user's own Anthropic agreement, organization settings and the LM Studio configuration on their machine decide
  what actually happens; MidiGenesis cannot see them.
- The blanket-claim checker matches known phrasings; it does not prove a document is accurate. Review remains
  necessary.
- Not legal advice.

## Evidence status

No statement in this review is observed provider behaviour; all provider facts are the providers' own statements.
No provider was contacted and no code was changed for MG-495.
