# Contract: Claude API verb route (MG-3655)

## Refusal codes (nothing is sent)
| Code | When |
|---|---|
| route.api.key_ring | the provider chain holds a multi-key ring |
| route.api.no_cap | no cost cap is set |
| route.api.unpriced | the model has no complete price |
| route.api.stopped | a spend refusal stopped this route session |
| route.api.busy | another send of this route is running |
| route.api.consent_required | no consent for this song covers the model, cap and key |
| route.api.record_unwritable | the open call record could not be written |
| journal.over_pot / journal.over_global / journal.* | the budget journal refused the reservation |
| gen.arms_mixed | records with more than one arm label were read as one set |

## Send outcome
`ok` with the reply; `failed` with the provider's failure code; `cancelled`; `spend_refused` (route stops).
Exactly one provider call per accepted send; zero for every refusal above.

## Provider entry point
`studio_verb_api`: the studio's Claude API chain for the verbs.

## Verb transport label
`Claude API <model> (key <label>)`, with ` mock` appended for a mock provider.
