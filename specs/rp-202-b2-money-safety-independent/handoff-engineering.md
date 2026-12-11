# Handoff to engineering (lead): RP-202 B2 fixtures

From the RP-202 ST proof (`docs/lab/research-review-audit/rp-202/st-money-proof.md`). Research does not implement;
these are the fixtures research needs to review B2. All on the exact Windows binary, zero sends, integer micro-USD.

| Class | Fixture the lead runs | Log fields research reviews | Lemma |
|---|---|---|---|
| 1 Competing processes | two processes reserve on one journal path with headroom for one | which reserve passed, refusal code, journal lines in order, 0 sends | L11, L6 |
| 2 Cap boundaries | §21 item 3 boundary set (exact admit, one micro over, block one micro short, V cap, V transfer, start after X draw) | amounts before/after, refusal codes | L1, L7, L8 |
| 3 Crashes | kill at each of the four recovery points | journal state after restart, held entries, no resend | L13, L4 |
| 4 Partial writes | short write on the reservation line | lane halted before send, quarantine | L11 |
| 5 Disk full | **new**: full disk at reservation flush | lane halted before send | L11 |
| 6 Corrupt journal | **new**: truncated last line at open | quarantine, lane halted | L11 |
| 7 Killed child | **new**: child killed mid-request; next writer takes the lock | held entries, replay before first check | L11, L4 |
| 8 Price change | price-hash change; m17 rise | stop before send; study halt, no later block | L2, L11 |
| 9 Overflow | **new**: amounts near the integer limit; a negative entry | halt before dispatch | L1, L11 |
| 10 Refusal vs 429 | §21 item 3 F10/F11 fixtures | no key switch, no resend, booking class | L12 |

Rows 5, 6, 7 and 9 have no fixture named in design v6.5 §21 item 3 (v6.5:525-538) although steer §9 lists them for B2
closure. Suggested placement: MG-1079 FR-003 (fixture set); MG-1127 supplies the w_ue bound (P1); MG-1150/1151 the NE6'
pair reservation inside the block. Premise P3's lock-release-on-death and replay-before-check clause should be stated in
MG-1079 FR-002 and shown by the class 7 fixture.
