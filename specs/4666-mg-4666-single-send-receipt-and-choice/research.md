# Research: MG-4666

Read at 609765cd20 on 2026-12-27, without a build. "Reached" means a caller in `src/`.

## 1. The findings that name MG-4666

| Finding | Still real? | Place | Covered by |
|---|---|---|---|
| MG-339 receipt of an answer | yes | `src/workspace/request_journal.cpp:210`, `:335`: no caller | nothing. The API verbs' receipt is MG-4803's |
| MG-341 the person's list with Retry and Abandon | yes | only a count, `src/gui/session_controls_bar.cpp:395` | this feature for the AI verbs; the journal's part open |
| MG-558, MG-559 no door for Send and Retry | yes | `src/workspace/retry_policy.cpp:310`: no caller; `resend()`, `api_verb_route.h:213`: no caller | this feature for the AI verbs |
| MG-575 the guide promises it | yes | `docs/guides/ai-composer.md:263`, `:569` | this feature |
| MG-1078 the dry run takes the run lock and reads budget profile and key ring ledger | yes | `tests/tools/real_validation.cpp:9935-9940`; on MG-4538's tip a6125d3d3f `:10220-10224` | nothing |
| MG-1211 the bridge host gets no journal | yes, a recorded difference | `tests/tools/real_validation.cpp:7697` | nothing; experiment tool only |
| MG-2986 alternate answer | yes | `src/workspace/request_journal.cpp:221`: `nativeFallback` is set by nobody | MG-4553 names it |
| MG-3588 call record written without a check | mostly closed | `src/qt/cli_studio_route.cpp:1124`, told at `src/gui/cli_verb_transport.cpp:101` | MG-4774. Open: the next send isn't stopped, and a stop during the send leaves no record |
| MG-3662 usage reading every 5 minutes in a run | yes | `src/ai/cli_usage_reader.cpp:127`: no caller | nothing |
| MG-682 comparison of arms, stop when satisfied | yes, no money | `src/orchestration/revision_arms.cpp:326`, `:218` | nothing |
| MG-2451 count in the status bar | closed | `src/gui/connection_status_indicator.cpp:46` | MG-4558 |
| MG-4048 list of places incomplete | yes, a document | `specs/4048-*/research.md:50` | nothing |
| MG-3592 stop on scope leak | yes | `src/cli/studio/studio_proof_d.cpp:118`: named after the run, nothing stops | nothing; proof run only |

The mark "sent" before the consent gate (`src/workspace/provider_budget.cpp:885`; gate below it, `src/qt/provider_factory.cpp:408-416`) is real but small: the gate asks nothing and answers at
once (`src/qt/consent.cpp:231`), and a refusal releases the amount. Only a stop within that moment leaves a request marked sent that wasn't. That errs on the careful side for money.

## 2. Decision: the door leads to the Claude API record, not to the request journal

- **Rationale**: no product path writes a request into the journal. Its only writer is the retry loop (`src/workspace/retry_policy.cpp:440`), and its only caller is a laboratory command
  (`src/evolution/lab_commands.cpp:946`). A window on it would always be empty. What a person really has is the open and uncertain requests of `calls.jsonl`.
- **Alternatives**: wire the journal first. That is the work of role tasks (MG-4647, MG-4603) and a feature of its own.

## 3. Decision: closing doesn't touch the budget journal

- **Rationale**: the ruling says that the old call stays booked at its worst case. A held reservation is exactly that. A settlement would need the limit lock and a second write that can fail between.
- **Alternatives**: settle as charged with the worst case: same sum, but it claims a charge that nobody knows. Settle as not sent: frees money, against the ruling.

## 4. Decision: the words of a request aren't stored

- **Rationale**: MG-4803 FR-008 and the privacy rules; raw text only with the person's opt-in. The fingerprint `request_sha256` is there but isn't needed for the choice.
- **Alternatives**: keep the sent text beside the record. It would make "Ask again" one press, but it is a privacy decision of the owner.

## 5. Decision: asked again counts as decided from the new open line on

- **Rationale**: the line is there already and is written before the send; no second write, no half state. MG-4716 kept such a call in the notice, because nobody could decide yet.

## 6. Where each paid route keeps its answer (ruling of 25 Dec)

Read at the code places below; a route marked "not read" has to be read before its own feature.

| Route | The answer is stored before it is used |
|---|---|
| AI verbs, Claude Code | yes: `replies/call-N.txt`, `src/qt/cli_studio_route.cpp:1096` |
| AI verbs, Claude API | **no**: only in memory (`api_verb_route.h:89`), plus the encrypted copy if the person chose it. MG-4803 names a lost answer but doesn't bring it back |
| tool loops of the composer | yes: `src/workspace/durable_tool_loop.cpp:515` and the turn's record before it |
| factory | yes: the attempt's folder |
| revisions, proof E, batches | not read |

By the letter of the ruling the Claude API route would have to refuse every send. This feature doesn't add a second route and doesn't change that: "Ask again" goes the same way as a first request.
Proposed as its own feature: the answer goes to a file beside the record before it is shown, as for Claude Code.

## 7. The three hours

Core 50 min, list window 40, panel and transport 40, tests with both paths 40, guide and lists 10. If it gets longer, story 3 (P2) is the part to move out.
