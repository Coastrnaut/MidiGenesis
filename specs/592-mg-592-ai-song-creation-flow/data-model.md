# Data model: MG-592

No new stored records. The flow step is derived:

| Durable state | Step |
|---|---|
| no brief draft, no plan attempt | brief |
| brief draft saved, no attempt; or latest attempt uncertain / refused / provider_failed | plan (with a note) |
| latest attempt proposed or offline_fallback, not adopted | review |
| latest attempt adopted | generate; approve once the composer session holds proposals |

Records written along the flow (all by existing authorities): brief draft (MG-447 checkpoint draft), plan.llm.request/result/adopted events (MG-593), plan revision and start decision (MG-452), session and tasks (MG-359), guided plan decision (MG-367), task moves to ready (MG-357), composer session record and candidate versions (MG-330).

Generation plan text: proposed MGL + reviewed title, key ("<tonic> <mode>"), first tempo, first metre, sections (name, bars; type/energy/harmony kept for unchanged names); must pass mgl::checkPlan.
