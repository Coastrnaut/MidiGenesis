# MG-558 Crash before dispatch: research notes

New sources S910, S911, S912 (registered in docs/lab/engineering/research/sources.json and source-register.md); reused S554
(TerminateProcess API), S459 (SQLite atomic commit), S556 and S791 (idempotency keys: a provider without idempotency
support cannot deduplicate a resent request, so a crash around dispatch must be treated as uncertain).

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S910 | Microsoft, Terminating a Process | Introduction; How Processes are Terminated | TerminateProcess stops every thread at once; no termination handler or DLL detach code runs. | If no code of the killed program runs after the point, whatever survives was durable at the point. | Graceful exit; in-process simulated restart. | `test_crash_before_dispatch` |
| S911 | Candea and Fox, Crash-Only Software (HotOS IX 2003) | Abstract | Recovery should be the normal startup path, so it is exercised constantly. | Reopening through the studio's own startup finds defects a direct recovery-function test misses. | Call `recoverSession` directly (kept as an inner check). | `reopenInStudio` in every slot |
| S912 | Zheng et al., Torturing Databases for Fun and Profit (OSDI 2014) | Abstract | Simulated power faults found ACID violations in all eight databases tested. | Claims are limited to the fault model injected; process kills are not power faults. | Claim power safety from process kills (rejected). | evidence labelling; MG-351 owner step |
| S554 | Microsoft, TerminateProcess function | Remarks | Termination is immediate and unconditional. | Same as S910 (API page). | - | - |
| S556 / S791 | IETF Idempotency-Key draft; Stripe idempotent requests | Introduction; overview | A server can only deduplicate a retried request when the client sends a key the server honours. | Without provider-side deduplication a resend after a crash may charge twice, so the person must acknowledge it. | Automatic resend (rejected). | `explicitRetryAfterUncertain` |

Decisions:

- Kill points K1 (intent committed), K2 (journal dispatch mark committed), K3 (inside the provider chain after its ledger
  dispatch mark, before the transport). K1 is "never sent"; K2 and K3 are conservatively "uncertain" although nothing
  was sent, because the program cannot prove that (autocreator.md section 5 item 1).
- The transport is the only stand-in: a scripted, labelled mock below every production chain layer, logging one line per
  attempt.

Limitations:

- Process-kill simulation only; no power cut, drive cache or file-system ordering fault is exercised (MG-351 keeps the
  hardware step owner-pending).
- Scripted providers only; this is protocol evidence, not model evidence.
- K1 dual view: the journal reports "never sent, nothing charged" while the provider budget ledger keeps the open
  reservation counted until the person sends or abandons (conservative MG-485 rule). The accounted total therefore stays
  unchanged; no refund is assumed.
