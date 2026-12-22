# Research: MG-2523
- R1 Name source: `ai::ProviderProfile::label` via `ProviderProfileRegistry::find(id)` (provider_profile.h:39, :83).
  Alternative: storing the name in the task row (rejected: changes stored projects; the label can change).
- R2 Secret-like screen: a label is secret-like when `redactPatterns` (secret_scan.h:34) or `replaceLongRuns` (:29)
  alters it; this covers "sk-", "sk-ant-" and long unbroken runs (FR-005) without a second rule list.
- R3 Back-compat: overloads with a defaulted null registry; callers unchanged (role_task_cards_panel.cpp:111,
  ai_activity.cpp). `lines()`/`text()` change only when a registry was given.
- R4 Planted faults: Q1 provider line built without the name although a registry is given (MG-468 reverted) -> ac01
  fails; Q2 a secret-like label shown; Q3 a guessed name for an unknown id; Q4 text changed with no registry.
