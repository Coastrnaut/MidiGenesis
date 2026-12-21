# Quickstart: Live batch route to the Claude API

Build `mg_core_tests`, `mg_qt_tests` and `mg_studio_tests`, then run `ctest -R "^backlog\.cap_0044\."`. Every server in these
tests is a stand-in on this computer. No key, no provider and no cost.

| Test | Shows |
|---|---|
| `backlog.cap_0044.ac05_live_batch_one_guarded_submission` | one submission, no redirect followed, every refusal before connecting |
| `backlog.cap_0044.ac06_live_batch_uncertain_not_resent` | lost, late and unreadable answers are uncertain and not repeated |
| `backlog.cap_0044.ac07_live_batch_results_same_host` | results from the same address, size limits, matching by name |
| `backlog.cap_0044.ac08_batch_offer_states_retention` | the statement in the offer; no offer without it |
| `backlog.cap_0044.ac09_studio_control_uses_live_route` | the window sends an accepted offer once and collects it |

## Fail checks

Each change is made, built, tested and undone:

1. The sent offer is not marked as used: `ac05` fails, the stand-in gets two submissions.
2. A lost answer is reported as "refused" and the offer stays usable: `ac06` fails.
3. The results are read from the address in the answer without the comparison: `ac07` fails, the second stand-in is contacted.
4. The retention rule is taken out: `ac08` fails.
5. The window sends without an acceptance: `ac09` fails.
