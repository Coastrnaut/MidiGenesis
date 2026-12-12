# MG-1196 implementation evidence (slot 6, branch feat/mg-896-1196-1162, 2026-12-12)

Lead decisions (reversible, recorded under the autonomous-run rule):

1. **Reference at 3190b5597 (T001, T001a, FR-011).** `git diff 3190b5597 9fa123984` shows the runner's S5a helper
   source (kS5aSystem, bounded, compilePlan, metricValue, GuardSet/measure, factsJson, factsFromS4, factsText and the
   bounds) byte-identical between the reference commit and the branch base, so "runner before" equals 3190b5597.
   `extract-reference.sh` copies that source verbatim from the 3190b5597 blob into
   `tests/fixtures/orchestration/s5a/reference_3190b5597.inc`; the test program builds it beside the prompt kit.
   `reference-3190b5597.tsv` (here and in the test fixtures) was printed by `s5a_reference_check print` from that copy
   only; the S5a system sha256 was also computed independently from the blob text with Python (equal:
   6126033b...c720a). The dev fixture songs are `tests/fixtures/mgl/genres/*.mgl` (5 plans), seed 1, 200 s target.
   `reference-check.txt`: core.s5a_reference passes (frozen copy == TSV, prompt kit == TSV, facts and user text
   byte-identical, also for seed 7 / 180 s). The TSV is a determinism pin in tests/fixtures/pins-manifest.json.
2. **Request bytes (T001b, T003, FR-012, SC-006).** `test_s5a_request_body` builds the runner's S5a request (system,
   one user turn, 4096 tokens, local reasoning default) from the 3190b5597 helpers and from the prompt kit and
   serializes both with the local provider's own body builder (`qt::buildChatCompletionsBody`): 0 differing bytes on
   all 5 fixtures (`request-bytes.txt`, sha256 per fixture, LF plan text). Byte check only: no server, no reply.
   The runner's assembly (`simple(model, kS5aSystem, user, maxTokens)`, model, limit, reasoning) is unchanged; only
   the user text now comes from `orch::s5aUserText`, proven equal.
3. **Measurement moved too.** Byte-identical facts for a released command need the runner's compile and guard
   measurement, so `compilePlanText` and `measureGuards` moved into the prompt kit as well (plan named only the text
   and the facts helpers); the runner keeps thin wrappers.
4. **Transport through the host (T007, T008; parked follow-up).** mg_studio_cli is Qt-free and network-free, and
   midigenesis_ws may not link Qt Network or provider code (MG-332 allow-list); raw sockets in src/ are refused by
   the threat model. `critique s5a` therefore does consent, loopback, prompt, hashes and reply handling itself and
   hands the one request to a new host port `Host::localModel`. No released host fills it yet: midigenesis_ws and
   midigenesis_studio_core refuse with `studio.host.no_local_model` (exit 7) after the consent and loopback checks,
   before writing anything (cli.studio_critique_facts checks this on the released binary). Wiring a network-capable
   host (an MG-332 allow-list change or a separate host linking mg_qtsupport) is a security-relevant architecture
   decision and is parked for the lead/owner as a new id; until then research uses its loopback script fallback
   (ledger notes of MG-1196). `local:qwen` stays refused for every other studio command (FR-009): s5a never goes
   through `resolveProvider`.
5. **Consent.** The grant the studio window records for an OpenAI-compatible server (provider
   `openai-compatible@<host:port>`, destination `http://<host:port>`, model) in the MG-896 store; the command line
   never records or asks for it.
6. **Raw text output.** `CommandRow::printsText` (trailing member): without --json a successful `critique facts`
   prints only its fact lines (`facts-pop.txt`, sha256 equals the TSV row for pop.mgl).

## Lead decision: catalog side effect of `critique s5a` (reversible)

`critique s5a` is catalogued with side effect `write`, not `provider`. The provider census
(cli.r6_studio_provider_state_census) drives every `provider` command through the project, mock, replay and budget
pipeline of `provider send`; `critique s5a` takes no project and accepts only local:qwen on a loopback endpoint, so
that contract does not fit. Consent is still required (`needs.consent` true) and checked before any request. In
midigenesis_ws there is no local-model host, so the catalogued command opens no connection at all. Revisit when
the network host of T011 is wired.
