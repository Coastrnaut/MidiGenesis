# Loop p: cut-off replies, output limits and cost estimates

Fifteen ledger items, checked on 2026-12-22. The code was read at origin/main f4571623; the engineering ledger was read
again at the main of 13:25 EST. Everything is by reading: nothing was built, run or sent. One result per item is in
`rp-loop-p.tsv`: 5 needs-engineering, 3 covered, 2 met, 2 duplicate, 2 not-worth-it, 1 owner.

## Real gaps, most important first

1. **The studio's AI panel shows a cut-off or empty reply as a complete one.** `src/ai/api_verb_route.cpp:279-282` takes
   any reply marked ok and never reads why it stopped. An Ask reply cut at the output limit is shown with "Answered"
   (`src/gui/ai_verb_panel.cpp:537`). For Create and for edits, an empty reply, or one cut before the song text starts,
   is shown and recorded as "The AI declined" (`src/ai/verb_reply.cpp:571-574`, `ai_verb_panel.cpp:510-513`). The Claude
   Code route has the same fault. A song text cut in the middle is refused correctly. (RP-593)
2. **A cut plan is not continued in the studio.** One continuation exists (MG-1128) but only the research runner turns
   it on (`tests/tools/real_validation.cpp:7410`). The studio asks once, with 8,192 tokens by default
   (`src/gui/ai_song_flow.cpp:193`). In one paid lane 32 of 136 plan attempts stopped at 8,192
   (`agents-1210b/b6-plan-token-failures.md`). The MG-1128 spec left this to a later id; none was found. (RP-468)
3. **The input estimate leaves out kept thinking.** `src/ai/keys/budget.cpp:79-91` counts text, tool calls and tool
   results, but not the thinking blocks that `src/ai/provider/toolloop.cpp:155` keeps and `src/qt/claude.cpp:81-88` sends
   back. The spending limits use this number. A test already says that the estimate is not an upper bound
   and allows 25%. How far off it is with thinking is not known. (RP-529)
4. **The studio's last message does not say that a role fell back offline.** It counts changes to approve
   (`src/gui/composer_session.cpp:675`). The finished summary function (`src/orchestration/role_run_report.cpp`) is called
   only by its own test, although MG-2826 AC-1 is recorded as pass. (RP-470)
5. **No command makes only the missing sections of a stopped song.** `compose --time-limit` keeps the finished sections
   and names the rest, but nothing takes that list. (RP-598)

The same pattern as in loop e: the budget pre-check for a plan, the cap-hit record (`budget.cpp:243`, `:297`; MG-678) and
the role shares of MG-3523 also have no caller outside tests. The unused form check is T1 in `rp-loop-e.md`.

## Engineering tasks

**T1. Carry the stop reason to the AI panel (RP-593).** Pass it through both routes and into the call record. Add two
codes, for example `ai.verb.reply_truncated` and `ai.verb.reply_empty`. Show a cut Ask reply with the words "cut off at
the output limit". Never call a cut or empty reply a decline. After a cut edit, offer to try one section; send nothing by
itself. Fits beside MG-3939 (pending), which keeps the text of a refused reply but does not cover this.
Accept when these planted replies are caught on both routes: a cut Ask reply recorded as "answered", an empty Create reply
recorded as "declined". A real decline must stay a decline.

**T2. Decide on plan continuation in the studio (RP-468).** Either turn on the one continuation or ask for a larger first
answer. If it is turned on, reserve the worst-case cost of both requests first and say "continuing once". Today that step
would say "The plan was not valid" (`ai_song_flow.cpp:224`), which would be wrong.
Accept when a mock cut plan gives one joined plan after two sends, a refused reservation sends nothing more, and a second
cut ends in the announced offline choice.

**T3. Count kept thinking in the estimate (RP-529).** Add the blocks that are sent back, without counting their text
twice. Best as one more case in MG-1374 (pending). Accept when a planted turn with 40 kB of thinking raises the estimate; the
unchanged code must fail this test.

**T4. Say which roles fell back (RP-470).** Call `roleRunSummary` at the end of a studio session and in the command-line
result, and keep it after reopening. Accept when a mock run with one cut role names that role, the reason and "offline"
in the final message; a plant that shows only the number of changes must fail.

**T5. Make only the missing sections (RP-598).** Take the list written by a stopped `compose` and make the rest. Accept
when a song stopped after two of four sections continues at section three and the first two stay byte-identical.
A small size of need: worth doing only if long offline songs are stopped in practice.

**Note for MG-3516.** The role loop allows as many calls as turns (`src/orchestration/roles/role.cpp:460`). The extra final
call without tools would be refused by our own budget unless that number is one higher.

## Run protocols

None. No item can be settled by a free offline run. Comparing output limits, role shares or cheaper settings needs paid
calls, and the study programme has ended.

**One question for the owner (RP-347):** may research spend a stated small cap on a paired comparison of cost per accepted
song? Recommendation: no. MG-1376 (pending) will measure that cost inside the product.

## Papers

No wrong statement was found in the lines read (manuscript 370, 1466-1508, 1797-1860, 2016-2024; technical report 365,
428-440, 613). The manuscript says that cut-off empty answers were booked as free. That is true for the frozen build; on
main they are charged when usage is reported (`src/ai/keys/key_ring.cpp:773`).

## Not checked

- No test was run. "Met" means that the code and its test were read.
- How the provider bills thinking that is sent back, and so the real size of gap 3.
- Request logs and paid-run checkpoints were not opened, as the brief says.
- The code changes on main after f4571623: only ledger changes were found among source, test and ledger files.
- "No id found" rests on ledger searches for: token, budget, truncated, cut off, cut short, output limit, stop reason,
  empty reply, reply, verb, continuation, plan continuation, thinking block, content block, reservation, ceiling, resume,
  missing section, remaining section, incomplete, fallback, final turn, loop limit, cap hits, role share.
