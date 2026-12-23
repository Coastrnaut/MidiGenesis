# Data model: host-supplied optional arm (MG-1341)

## HostBackend (what a host supplies; in memory only)

| Field | Type | Rule |
|-------|------|------|
| name | string | equals the requested name; 1..64 of [A-Za-z0-9._-] |
| provider | ModelProvider | non-null; its `isMock()` decides the mock flag |
| live | bool | declared by the host; refused when true and `isMock()` is true |
| worstUsd | optional number >= 0 | worst-case cost per call; absent → `studio.provider.price_unknown` |

## Run manifest additions (`mg.studio.provider_run`, host route only)

| Field | Type | Rule |
|-------|------|------|
| provider_class | string | `host` |
| backend | string | the backend name |
| live | bool | from R3 of research.md |
| is_mock | bool | from the provider object |
| consent_scope | string | `host:<name>` |
| wire_receipt | object | {backend, request_hash, response_hash or null, transport_attempts (0 or 1)} |

Other routes' manifests are unchanged byte for byte.

## Arm cell (`mg.evidence.arm_cell/1`, one JSONL line)

| Field | Type | Rule |
|-------|------|------|
| cell | string | unique per file |
| arm | string | default `default` when missing |
| arm_kind | enum | `default`, `optional`; missing → `default` |
| route | enum | `offline`, `mock`, `replay`, `fixture`, `host_live` |
| backend | string or null | required for `fixture` and `host_live` |
| backend_available | bool | missing → true |
| label | enum | `offline`, `mock`, `replay`, `fixture`, `live` |
| outcome | enum | `pass`, `fail`, `not_run` |

Rules: an optional cell with backend_available false must be `not_run`; label `live` only with route `host_live`; all
cells of one arm share route, backend and label.

## Arm check report (`mg.evidence.arm_check/1`)

{arms: [{arm, kind, state ran|not_run, cells, pass, fail, not_run}], default_verdict pass|fail|incomplete,
default_verdict_all_cells, refusals: [{cell, reason}]}.
