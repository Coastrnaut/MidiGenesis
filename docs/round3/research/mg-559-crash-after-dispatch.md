# MG-559 Crash after dispatch: research notes

Registered sources S910 and S911 (added with MG-558); reused S459 (SQLite atomic commit), S556 and S791 (idempotency
keys), S400 (Claude API errors and retries).

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S910 | Microsoft, Terminating a Process | How Processes are Terminated | No code of a terminated process runs after the termination. | A kill during the call or inside the receipt leaves exactly what was committed before it. | Graceful exit (runs clean-up). | `test_crash_after_dispatch` |
| S911 | Candea and Fox, Crash-Only Software | Abstract | Recovery is the normal startup path. | Reopening through the studio's startup is the right oracle. | Direct recovery call only. | `reopenInStudio` |
| S459 | SQLite, Atomic Commit In SQLite | 1; 4.2-4.6 | A transaction that did not reach its commit is rolled back on the next open. | A kill before the receipt's COMMIT leaves no candidate and no proposal. | Test-only hook inside the journal (rejected). | `receiptInTransaction` |
| S556 / S791 | IETF Idempotency-Key draft; Stripe idempotent requests | Introduction; overview | Deduplication of a retried request needs a key the server honours. | Without provider deduplication a resend may charge twice, so only an acknowledged retry sends and nothing is refunded by assumption. | Automatic resend; refund on recovery (both rejected). | `abandonKeepsChargeAndRetryIsExplicit`, `sensitivity` |
| S400 | Claude API errors | HTTP errors; retries | Errors and timeouts can leave the outcome of a request unknown to the client. | A lost answer is presented as "outcome unknown, may already have been charged". | Present as failed and free (rejected). | `inCall` |

Decisions:

- Kill points: during the call (after the transport recorded the attempt), after the answer arrived (ledger settled),
  and inside the receipt transaction before COMMIT (statement hook).
- "No refund assumption": the accounted total equals the acknowledged one after reopening and after abandoning; the
  ledger record keeps its state (open stays charged at its reservation, settled keeps its reported cost).

Limitations:

- Process-kill simulation only; no power cut (MG-351 owner step). Scripted, labelled providers only: protocol evidence,
  not model evidence.
- The scripted answer's reported usage is a test value; the accounted figures (13130 micros reserved, 1600 micros
  settled) follow the test price table, not any real tariff.
