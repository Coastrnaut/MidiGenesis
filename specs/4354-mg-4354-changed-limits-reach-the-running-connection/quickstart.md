# Quickstart: checking MG-4354

No provider, no key: the studio window without a screen and a stand-in that counts requests.

1. Build `mg_core_tests mg_qt_tests mg_studio_tests` in Release.
2. Run the tests named in [spec.md](spec.md), and `test_consent_gate`, `test_mg4280_compose_limits`, `test_mg4287_every_send_booked`, `test_mg4318_settings_keep_newer`,
   `test_verb_api_route_follows_limits`, `test_cost_token_panel`, `test_provider_parameters_panel`: all green.
3. By hand with a local model: make a song, set *Requests per session* to 1, make another: nothing is sent and the message names the limit. Open *Cost and tokens*: the limit is there.
4. Planted faults: one build each, taken back afterwards. A fault that turns no test red, or another one, is a finding.
