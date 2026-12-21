# Data model: MG-1459

**Critique record** (`mg.studio.critique/1`, event `studio.critique.recorded`): unchanged fields. For the local critic:
`critic` `role`, `state` `staged`, `provenance` = {`source` `local`, `provider_class` `local`, `is_mock` false,
`live` = sent, `remote` false, `cost_usd` 0, `calls`, `fallback_reason`, `endpoint`, `model`, `sent`}.

**Refusal result** (error envelope, nothing recorded): `recorded` false, `provenance` as above with `sent` false.

States: requested -> (consent missing: refused 8) | (not loopback / no host network / unreachable: refused 7) |
(sent, failed: provider error 10) | (sent, answered: staged critique recorded, 0).
