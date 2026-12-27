# Outside converge: MG-1291

- Date: 2026-12-24
- Commit: fc642405e1 (read in the code copy at main f6810460c9; no src/ or tests/ change since)
- Batch: batch-01
- Outcome: converged (0 gaps)

Entry chain used below (studio window, compose with Claude or local): studio_shell.cpp:1266 `songConnection()` ->
ai_connection.cpp:556 `route(StudioComposeClaude, "planning a song")` -> ai_connection.cpp:448 `route` ->
:460 `offeredCloudRoute` (:386-443) or :463 `sendDisclosureFor` + :478 `confirmRecipient` (consentdialog.cpp:83-107) ->
online_offer.cpp policy (`acknowledgeDisclosure` :184, `mayContact` :179, `offerCloud` :208, `answerCloudOffer` :216).
Other window callers: ai_connection.cpp:618 (marked part), :1227 (AI verb), mainwindow.cpp:2311, provider_studio.cpp:1206
(status check and batch), composer_session.cpp:427/442.
Tests: B = `backlog.mg_1291.ac01_switch_disclosure_cloud_offer` (tier_gate, Passed; tests/online_offer.cmake:15,
source tests/core_standalone/mg1291_disclosure_offer_check.cpp); E = `test_ai_connection_e2e` (tier_gate, Passed;
cases anotherRecipientIsShownFirst :668, localFailureOffersClaudeOnce :709); K = `test_batch_control` (tier_gate, Passed;
aBatchAfterASwitchShowsTheRecipientFirst :101); D = `docs.guide_privacy_security` (tier_fast,tier_gate, Passed).

| Item | (a) caller from entry point | (b) gate test | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 new recipient shown before first send | chain above; ai_connection.cpp:463-491, online_offer.cpp:179/195 | B; E anotherRecipientIsShownFirst | "the new recipient was not shown to you yet; nothing was sent" (online_offer.cpp:195); E checks "nothing was sent" | no |
| FR-002 destination, model, feature, retention with source and date | online_offer.cpp:56-70 `sendDisclosureFor`/`sendDisclosureLines`, shown by consentdialog.cpp:92 | B; E (checks model name and "another AI, destination or model") | "Used for:", "What the recipient keeps:", "How sure this is:"; E checks the model line | no |
| FR-003 stale disclosure refused | online_offer.cpp:188 `offer.disclosure_stale` | B (plant: any text counts, :103) | "this describes another recipient ... nothing was sent"; B checks the code | no |
| FR-004 grant does not skip | ai_connection.cpp:478 (`need` from the switch, not the grant) | E (grant Persistent yet prompt shown) | — | no |
| FR-005 cloud offered on local failure | ai_connection.cpp:460 -> :386-404 `offeredCloudRoute` | B; E localFailureOffersClaudeOnce | guide line "Claude is offered, never used by itself" (privacy-security.md:37); D | no |
| FR-006 decline 0 / accept exactly 1 in scope | ai_connection.cpp:421/430 (decline), :435-443 (`OneRequestProvider`) | B (counting mocks); E (calls counted) | — | no |
| FR-007 implicit switch refused | online_offer.cpp:237 `offer.switch_refused` | B (plant silentSwitch :149) | "work is never moved to another provider automatically"; B checks the code | no |
| FR-008 window presents both on every entry | callers listed above incl. batch (provider_studio.cpp:1206) | E; K | dialog text; E checks it | no |
| FR-009 mocks only, no spend | test sources use counting mocks only | B, E, K | — | no |
| FR-010 named test covers US1, US2, plants | tests/online_offer.cmake:15-16 | B Passed | — | no |
| SC-001 0 requests before acknowledgement | as FR-001 | B; E | — | no |
| SC-002 decline 0, accept 1 with 3 of 3 scope fields | as FR-006 | B; E | — | no |
| SC-003 both plants fail the test | B :103 and :149 (plants run inside the test) | B Passed | — | no |

Record note (not a code gap): every task box T001-T011 in tasks.md is still `[ ]` although the work is in the tree and
its tests passed in gate 2. Nothing ticked here. No Convergence phase appended.
