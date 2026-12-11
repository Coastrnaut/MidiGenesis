# R8F39 planning note: consent, no-send, budgets and privacy

Status: static planning only (no MG ids yet, no builds, no runs, no provider calls). Branch round8/plan-f27-f06.
Every paid path stays untouched until the paid window closes (Sat 2026-12-12 23:59 EST) and X06. Nothing here
changes a live limit, cap, share, key ring or the operator contract. Never use `real_validation fullsong --dry-run`
as a no-send probe.

## 1. Scope (from the plan handle)

R8F39 (phase 2B early, 6 final; entry 10, 08, 46 interfaces staged; owner/reviewer security/provider and
independent QA): fix the reported fullsong dry-run send after X06; transport spy; separate execution and
authorization from input definitions; owner-only data caps; exact cost reserve and uncertain journal; no silent
retry or provider switch; distinguish the cumulative share cap from a per-attempt incremental allowance and
regression-test the documented cumulative-cap confusion; separate request and operation deadlines and a
concurrency lane; audit actual limits, the W07 album-bible 4096 truncation and the 8192-token / 300-600 s issue;
redact wire logs; no real spend during tests.
Exit: mock zero paid transport, insufficient/concurrent cap refusal, uncertain no resend, explicit consent,
truncation and long redaction; no live cap change, no secret exposure.

Acceptance references (§6.2 "F39 acceptance references"): R8F39-AC01 dry-run (zero transport, worst-case
preflight, planted send fails), AC02 budget (refuse before send; no overflow on concurrent reservations), AC03
uncertain (no automatic resend; human approval), AC04 consent (no cloud fallback; provider swap refused), AC05
truncation (explicit failure, cost tracked, no accepted incomplete plan), AC06 leak (no secret in log/manifest;
adversarial long input bounded).

## 2. Current code inventory (file:line)

Paid developer tool (host: mg_qt_tests; frozen and hashed by MG-769 for the paid runs)
- tests/tools/real_validation.h:9-31: kHardCapUsd 91.711733 (legacy), shares research 500 / engineering 400 /
  reserve 100 (owner-only, no flag), opening balance outside the 1000 USD ring cap. :33-50 wire log fields
  (dispatch/result/notice; no prompt or answer text).
- tests/tools/real_validation.cpp (4,951 lines): header contract :8-50 (worst case = (input estimate + 400) x
  max(input, cache-write) + max_tokens x output; stop after any failure; no resend). spendTotal :199, part still held
  at worst case :221; cross-process ledger mutex through the platform seam :243 (Local\MidiGenesisRealSpendLedger);
  wire guard :255-545 (cap check and dispatch line under the lock :399-468); wireLogTotals :566-620;
  ReplayProvider checkpoint, uncertain_not_resent :625-805; dry-run preflight :1107-1190 (kDryTurnReturnTokens 4096
  at :1113; writes dry-run.json, prints "nothing is sent"); share cap clamp :4666-4676 (`--cap` clamped to the share
  or kHardCapUsd).
- Commands :4924-4944: resume, resolve, fullsong, bench, connect, aisong, production, spend-total, preflight probe.
  Command functions: cmdResume :1391, cmdResolve :1564, cmdFullSong :1967, cmdBench :2210, cmdConnect :2521,
  cmdAiSong :2803, cmdProduction :4290, cmdSpendTotal :4733, cmdPreflightProbe :4829.
- Static finding on the fullsong dry-run send: `dry-run` is read only by bench (:2216), aisong (:2787) and production
  (:4295). cmdFullSong (:1967-2209) never reads it, so `fullsong --dry-run yes` runs the real path. Whether unknown
  keys are refused by the argument parser must be checked; the reported sends say they are not. Fix after X06:
  every command refuses unknown keys, and fullsong either supports a real no-send dry run or refuses `--dry-run`.
- Timeouts: fullsong/bench/aisong default 300 s for Claude, 900 s local (:2003, :1452, :2319, :2887); production
  600 s Claude, 900 s local (:4373, :4381); limits clamp to 600 s (:1231, :1288). Max tokens: fullsong 3000 Claude /
  8192 local (:2001). Production stages S0 and AB (album bible) use 4096 output tokens (:3291, :3304); AB output over
  64 KiB or not schema is "unusable" (:3745-3747). This is the W07 truncation site.
- Tests: tests/qt/test_real_validation_connect.cpp drives the same code against a loopback mock HTTP server
  (tests/support/mock_http_server.h; never the Claude API, :4-6).

Product safety code (Qt-free unless noted)
- Budget: src/ai/budget.cpp (estimateCost :41, estimateInputTokensUpperBound :79, preflightEstimate :93,
  stricterLimits :106, validateLimits :121).
- Key ring: src/ai/key_ring.cpp (worstMicros ceil :41, chargedMicros :42, spentMap :54, validateKeySecret :71,
  rollover reasons :96-107); vault src/qt/key_ring_vault.cpp (Qt, DPAPI on Windows).
- Consent: src/ai/consent_policy.cpp:19-35 (consentRequired; the action never exempts; loopback exempt only by
  policy); src/qt/consent.cpp:38-84 ConsentStore (grant, revoke, revokeAll, revocation listeners); GUI dialog
  src/gui/consentdialog.cpp.
- Workspace ledger: src/workspace/provider_budget.cpp (admit :55, attemptCharge :84, sumUsage :114,
  costToMicros :131, ProviderBudgetLedger :141); provider_pause.cpp (record :73, pending :98, resolve :106,
  FailoverPolicyProvider::send :181, the no-silent-switch gate); provider_audit.cpp.
- Provider chain: src/qt/provider_factory.cpp (ValidatingProvider :18, realAdapter :49, adoptReservation :86,
  reservationFor :92, cancel :105).
- Studio CLI (Qt-free, mock and replay only): src/cli/studio_provider.cpp (consent :160, budget :172, admission
  without reserving :202, failure classes :237).
- Transport spy counters: src/qt/transport_counters.cpp:13-24 (attempts, host lookups, network objects).
- Redaction: src/ai/privacy.cpp uses std::regex (:11, :33-42); session secrets :95-119; redactText :147. Comments
  :126 and :163 record the POSIX stack bound and MSVC error_complexity. tests/core_standalone/
  redaction_long_input_check.cpp:68-74: MSVC regex has no size bound; 200k chars took 150 s on windows-ci and 1.2 M
  passed 600 s. This is both a privacy (AC06 bounded) and a CI speed issue (F27 P3b).

## 3. Proposed design

3.1 One authorization record, separate from input (AC02, AC04). `mg.auth/1`: mode (offline | mock | replay | dry |
local_model | paid), study id and version, operator scope, provider and model, cumulative share cap, per-attempt
incremental allowance, time window, environment pin. Owner-only fields live in an owner config, never in a
definition, CLI flag or input file. A definition or flag can only lower a limit.

3.2 Cumulative vs incremental (plan finding). Model two numbers explicitly: share_cap_cumulative (compared with
spend_total + reserved + worst case) and attempt_allowance (compared with this attempt's worst case only). The
operator's current "song cap = S + 2.40" rule becomes attempt_allowance 2.40 with S read by the tool. Regression
test: a caller passing an incremental number where the cumulative one is expected is refused with a named reason.

3.3 Transport spy and no-send (AC01). Every no-send mode (offline, mock, replay, dry) runs with the spy armed;
the spy fails the run on any attempt, lookup or network object. The planted negative is a mock provider that tries
one real request. All commands refuse unknown keys. fullsong gets a real dry path or refuses --dry-run.

3.4 Reserve, uncertain and deadlines (AC02, AC03). Reuse the wire guard's lock-then-reserve order and the ring's
micro-dollar arithmetic; concurrent reservations are tested with two processes on the ledger mutex. Uncertain
stays reserved until a human resolves it (existing resolve command), never resent. Separate request timeout,
whole-operation deadline and a named concurrency lane per provider; values from the authorization record, measured
before any change to 300/600 s or 4096/8192 limits.

3.5 Paid program out of the test executable (with F27-C and F46). After X06: move real_validation from
mg_qt_tests into its own small program (e.g. mg_real_run) that links the provider chain; mg_qt_tests keeps only
mock tests of the shared code. The freeze tool list (tests/evidence/freeze_tools/freeze_tools.cmake:131 checks
"mg_qt_tests" as real_validation's host) and the operator contract change together in one reviewed step with a new
contract version; RC1 records keep naming mg_qt_tests.

3.6 Truncation (AC05). A response with stop_reason max_tokens is a failed attempt with cost recorded, never an
accepted plan; album bible and S0 limits are reviewed with measured output sizes before any change.

3.7 Redaction (AC06). Replace the regex redaction path with a bounded linear scanner (shared with F10), keeping
the fail-closed rule (withhold rather than reveal) and the existing cases; adversarial long input bounded in time
on MSVC, GCC and Clang.

## 4. File ownership

F39 will touch (after X06 for anything on the paid path): tests/tools/real_validation.*, src/ai/budget.cpp,
src/ai/key_ring.cpp, src/ai/consent_policy.cpp, src/ai/privacy.cpp (with F10), src/qt/consent.cpp,
src/qt/provider_factory.cpp, src/qt/transport_counters.cpp, src/workspace/provider_budget.cpp,
provider_pause.cpp, provider_audit.cpp, src/cli/studio_provider.cpp, their tests, and the authorization schema.
F39 will not touch: CMake targets and presets (F27-C does the program split), mg_evidence kit code (F46 calls the
F39 boundary), generators, frozen records, deviation logs, operator-contract text owned by research/PM (F39 sends
the proposed contract change for approval).

## 5. Predecessors

X06 (any change to paid code or limits), F10 bounded parsers (redaction), F08 utilities/errors, F46 interfaces
staged (authorization record shared with KIT-02), F27-C for the program split.

## 6. Independent oracle and test plan

- AC01: synthetic fullsong with spy in dry mode => zero attempts and a worst-case preflight file; planted send
  fails. Never probed against a real key.
- AC02: remaining cap below worst case => refused before send; two processes reserving at once never exceed the
  cap (ledger file checked by an independent reader).
- AC03: mock timeout after possible dispatch => uncertain_not_resent line, reserve kept, resend only through
  explicit resolve.
- AC04: cloud denied, local chosen => no cloud call, reason shown; provider swap refused (FailoverPolicyProvider).
- AC05: mock album bible cut at max_tokens => failed attempt with cost, no accepted plan.
- AC06: synthetic token and private path in errors, wire log and manifest => absent; 1.2 M-char input finishes
  within a declared bound on all three platforms.
- Cumulative/incremental confusion test (3.2).

## 7. Risks

- Touching live paid code in the window: forbidden; all edits wait for X06; only notes now.
- Contract drift between tool and operator docs: one change, reviewed by research and PM.
- Redaction rewrite reveals text: fail-closed tests and adversarial corpus before switching.

## 8. Open questions (recommended default)

1. New paid program name and location: default `mg_real_run` under tools/real/ (not tests/), built only with the
   research-tools option.
2. Are the 300/600 s and 4096/8192 limits changed in Round 8? Default no change until measured output sizes are
   reviewed; then an owner decision.
3. Does fullsong need a dry path at all? Default yes (preflight parity with production), else refuse the flag.
4. Authorization record location: default owner config outside the repository, path given by argv, never by env.
