# MG-479 Per-role configuration: research notes

Round 3 research note. One new source (S864) and one registered source (S311) inform MG-479; both are recorded in
docs/lab/engineering/research/sources.json and docs/lab/engineering/research/source-register.md.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S864 | Nielsen, The Power of Defaults (NN/g, 2005) | The Top Hit's Attraction; Default Values Beyond Search | People mostly keep defaults; defaults must be chosen deliberately because they steer what people do. | Changing one role in one song must never change the default or other roles; the preview says what stays. | Writing the per-user routing default (rejected: affects every song); applying to all tasks at once (rejected). | `core.role_configuration` unchanged routing, roles and tasks |
| S311 | HAX Toolkit, Guidelines for Human-AI Interaction (reused) | G17 provide global controls; G18 notify users about changes | Let people control AI behaviour globally and tell them when behaviour changes. | Role settings are explicit, versioned and stated before saving; applying them is a separate, visible step. | Silent reassignment (rejected). | `test_role_config_panel` |

Decisions without an external source:

- A model is chosen by choosing a provider profile (one exact provider and model, MG-483).
- Consent is decided by the existing MG-486 rule and confirmed by the person before saving and again before applying.
- Configurations are append-only `role.config` events with profile references only (no credential, key, e-mail or
  path); no migration.

Limitations:

- The per-task request budget is recorded on applied tasks for runners; existing dispatch paths enforce the MG-485
  session and role budgets.
- No real provider was contacted (descriptions only); the panel is undocked.
