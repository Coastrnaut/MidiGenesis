# b98 part 5: request and repair contract, halt verdict, closeout receipts (13.R8 items 8-9)

Doc-only, outcome-blind, 2026-12-10. Code facts at 3190b5597 are from b85r6 9.1 (V there); nothing re-run. MG-1101
provider conformance was not checked against provider documentation here (U).

## 1. The 14 contract points with R7's amendments (item 8)

| # | b85r6 9.3 point (V text) | R7 amendment (r7.md:100-111) | v5 contract text (I) |
|---|---|---|---|
| 1 | One per-song ceiling layer (C, input, output, requests, wall), refuse before dispatch if committed + worst > ceiling | accept; wall latency needs deadline/cancel | One authoritative layer; reserve-before-dispatch on every dimension; a hard deadline with cancellation; no request after expiry; stop classified (part 1 §11). |
| 2 | Run/share/key caps cannot bind first; non-study stops are administrative | accept; whole-pair reservation; initiated = assigned-policy failure | External blocks before a start: missing. After initiation: assigned-policy failure, sensitivity row; expensive GEN cells are never removed. |
| 3 | Per-request log: uncached-equivalent, committed-before, cap hash, ms time | accept; stable request/attempt ids across resume; no result fields in operator trigger | As stated, plus settled/held amount, price table and estimator hash, stable ids; operator triggers carry no Q field. |
| 4 | Hidden-ceiling sentinel test | accept | Sentinel ceiling values never appear in any request, tool description, tool result, error or truncation text. |
| 5 | Prefix-equivalence mocks at C, 0.75C, 0.5C | accept; check request, schema, result truncation, terminal trigger, tool outputs/errors | Byte-identical prefixes up to the predicted stop; else the curve is "trajectory sensitivity", no higher-cap inference. |
| 6 | No budget-dependent adaptation | accept | No trimming of max_tokens, tool turns, terminal timing or retries by remaining budget. |
| 7 | One process per song | accept, or proven equivalent reset | Pair reservation survives child death; no song mutated by a prior crash or stop. |
| 8 | Reruns after zero-token refusal: ceiling per attempt, last scored | **countered**: no cap reset; only a definitive no-token rejection by a registered rule, within the cell's resource limit; unknown sends never retry | Withdrawn as written; v5: at most one registered same-cell retry after a definitive zero-token no-send, no cap reset, first attempt recorded (research concedes C-10). |
| 9 | Same full issue text both arms; previous-draft policy equal | accept; no oracle/hidden-budget leak via truncation, cancel or provider diagnostics | As stated; 20-line deterministic order; ordinary check separate from NE5'. |
| 10 | One failed-attempt definition (unparsable, ingest reject, tool-loop stop, invalid final, truncated) | accept as **answer defects**; transport, budget, cancel, deadline, unknown dispatch are stops; model content refusal predefined | Answer defects consume a repair in both arms; stops do not; a valid content refusal = assigned-policy failure, no repair unless a symmetric rule allows it. |
| 11 | N = 3 including MG-1101 final turn | accept <= 3 requests/attempt incl. terminal, <= 2 repairs; never maxIterations = N plus one | N counts every dispatch; accept-on-check ends the attempt; if finalisation cannot fit, no-go/redesign before the pilot. |
| 12 | After exhaustion: continue or halt, frozen and equal | **recommend halt** | Halt (section 2). |
| 13 | critique 0, no provider subset | accept; all required windows model-directed; no hidden native fill; no automatic resend | As stated. |
| 14 | If N = 3 is unfair, change before the pilot | accept N = 3 if F0 proves it; N = 4 only prospectively, requalify n_G | As stated (V4-2). |

Extra no-send fixtures (R7, r7.md:113) join F1-F5: early acceptance with exactly one request; tool call then terminal
answer; accepted checked draft final byte for byte; last tool response with no final capacity refuses (no N+1); malformed
tool args, multi-tool response, unmatched/duplicate ids; tool error needing a valid protocol response; first and last
answer defects with repairs exhausted; truncation recovered within repairs; definitive no-send vs uncertain/partial/
charged; cap at the exact boundary and one unit over; cancel before/during the terminal request; crash after a tool result
before checkpoint; resume never re-dispatches an uncertain request or resets counts. Asserted: accepted_at, repair counts,
identical terminal classification, total requests <= N, no post-stop sends. No claim that current tests pass (U).

**MG-1101 (terminal request with tool history and empty/omitted tools): BLOCKED** until the lead documents the official
Messages/tool-use contract for the pinned API/SDK version (source, date) and an offline serialized-payload test shows
valid tool_use/tool_result pairing with no orphan, deletion or flattening; if docs are ambiguous, only an
owner-authorised, capped, synthetic, non-study conformance probe could settle it (none authorised). A terminal answer that
requests a tool is an invalid final, never dispatched.

## 2. Halt verdict (item 8): **halt the song**

Once a required window exhausts its two repairs, or meets a provider, budget, deadline or cancel stop, the song is
halted; remaining windows are `not_attempted`; equal rule in both arms; no native fill. Reasons (I):

1. **Q is already 0.** Q10/Q11 need every required window's accepted model answer; a window without one cannot become
   qualified later. Continuing cannot change the primary outcome, so halting is outcome-neutral for Q.
2. **It saves scarce money and keeps C meaningful**: later windows would spend allowance and could hit C, mixing two stop
   reasons in one song.
3. **It avoids contaminated context**: later windows would be written against a song with a hole, changing their requests.
4. Cost: mechanism measures for later windows are lost (reported as not_attempted counts). It also makes failed songs
   cheaper, a cost/outcome link; part 2 §5 shows the extension rule still covers under such links in research's models,
   and option A keeps the core primary regardless.
5. Product recovery (continue, regenerate, announce) is a separate product contract (MG-1141), not the study rule.

## 3. Closeout receipts R-1..R-4: current state at about 13:20 EST (item 9)

| Receipt | State (labels) | Evidence | Next |
|---|---|---|---|
| **R-1 record inventory** | **Stage 1 (process) done**: 82 rows; 23 ended recorded, 1 closed by ruling, 3 not_run of record, 3 not run by design, 2 stopped before send, 8 ended with status U, 3 running, 39 queued (V: b96:179-195, commit 623483ccc). Offline at most 15 of 40 final at the 12:57-12:59 snapshot (V: b96:195). Stage 2 (results) waits for T6 (R7 §1 two-stage, accepted). | b96 | b80 B7 status reads for E05, E10, E48, E50, E51, E57; M6 end report; refresh at T6 |
| **R-2 independent internal review** | **Packet landed** at 076ed1d28 (V: git log): pre-T6 dry review 2 blockers (D-01 MCP wording, D-02 RR pooling), 11 majors, 29 minors; 20 placeholders; Table 11 items 26-50 present and 25/25 consistent; 34 of b46's 44 limitation items not yet in the manuscript (V: b97:19-30, :134-135). Internal, not external peer review (R7 §1). | b97 | disposition all 42 findings (0 open blocker/major at sign-off, b97:45); REV-17 on filled text after T6 |
| **R-3 provenance, reproduction, limitations** | Open (R: b85r6 1.2 receipt 3). Paid-half manifest check done 1,541/1,541 (R: b80 A6); XC-06 bin-root 46/46, XC-10 rest, MG-1031 sweep, W/WSL/macOS legs, §70 per-line bounds (b83 B9) still to do; USD 6.40 residue stated "about 6.40 unreconciled, under review" until reconciled (R: rulings §62). Unavailable legs = "not reproduced: reason", never pass (R7 §1). | b85r6 part 1-2 §1.2; b96 §8 (legs queued) | after the quiet window and T6; lead builds |
| **R-4 draft and transition** | Open (R: b85r6 1.2 receipt 4): named research/paper SHA (no tag), X06 owner signature, E1-E16 disposed, owner packet XC-28, 26-topic crosswalk. Depends on R-1..R-3. | b80 phase E; b85r6 | after T6; X06 conditions kept distinct from full manuscript acceptance (R7 §1) |

RC1 closeout does not depend on this study (R: b85r6 1.3; R7 §1 "no dependency on the future study's activation").
