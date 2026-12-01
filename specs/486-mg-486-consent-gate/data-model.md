# Data model: MG-486

| Entity | Fields | Rules |
|---|---|---|
| ConsentPolicy | loopback: exempt \| require | Default exempt. Stored as `providers/consent/loopback`. A missing key loads exempt; any other value loads require. |
| ProviderAction | generate \| status_check \| model_list | Never changes the consent decision; recorded for diagnostics only. |
| ConsentDecision | required: bool | `consentRequired(kind, remote, policy, action)`: Claude true; local compatible remote or (loopback and require); offline/mock false. |
| ChainRecord (extended) | consentRequired: bool, consentSource: gate \| embedded \| none | `none` only when not required. |
| Consent grant (MG-171, unchanged) | provider, destination, model, scope | Session scope is memory only; persistent stores only the identity. |

State: a gate is open (grant exists), closed (no grant), or revoked (permanent for that gate instance).
