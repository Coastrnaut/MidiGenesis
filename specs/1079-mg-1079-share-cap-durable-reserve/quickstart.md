# Quickstart: MG-1079 validation (mock only)

Build and test through the tokens from the slot root (see MG-1078 quickstart), with
`-R "^^(core\.budget_^|core\.provider_budget_^|test_real_validation_budget^|test_real_song_production^|core\.key_ring^|docs\.audit_fields)"`.
Expected: 17 tool cases and 4 core cases print OK; without a profile the production mock output equals the pre-feature
golden. No real ledger, key or network is touched.
