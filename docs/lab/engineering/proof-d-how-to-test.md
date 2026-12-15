# Proof D: how to test the Claude Code route in the studio

For the owner. Only you make the four live sends; no agent sends anything. Full rules:
specs/3592-mg-3592-proof-d-cases/protocol.md.

## Before you start

- Claude Code is installed and signed in with your subscription. No API-key variable (such as `ANTHROPIC_API_KEY`) is
  set, or every send is refused with `cli.api_key_source`.
- The captured cases pass (`proof_d: 24/24 cases, round_trip: 2/2, real_calls: 0`) and the PM has given the GO.

## 1. Choose Claude Code (once)

1. Start `midigenesis_studio` and open the song for the proof (File > Open, or start one on the simple page).
2. Tools > Settings... (Ctrl+,) > AI. In the "Claude Code (subscription)" box tick "Use Claude Code (subscription) for
   the studio's AI actions". Press "Find Claude Code" if no version is shown.
3. Model: type the full model id (starting with claude-; none is built in). "Pause at five-hour usage": 95 or lower.
   "Proof run": "proof D". Press Apply. The box then reads "Connected AI: Claude Code (subscription) <version>".

## 2. Each send: the steps

Open View > Panels > Composer session (the "AI composer" panel) and choose its "AI verbs" tab.

1. "Verb:" choose the verb, type the sentence in "Sentence:", set the scope, press "Prepare send...". A question
   appears first when the sentence is unclear: pick a choice and press "Answer".
2. Press "Send". The "Send to Claude Code (subscription)" window shows the exact text (size, SHA-256), model, version
   and "Proof D sends left: N". Nothing is sent yet.
   Track names are sent as they are on this route (not aliased); the window shows them, so check them before Send.
3. Usage readings: in a terminal run `claude` and type `/usage`; it shows the current session (five-hour) and the
   weekly percentage. Type both into "Five-hour usage:" and "Weekly usage:", press "Use these readings", then "Send".
   A reading is valid for 10 minutes and never after a send: enter fresh readings before every send.
4. The first send of a song asks "Allow Claude Code (subscription)?": press "Allow".

## 3a. Refusal path (testable now, weekly usage at or above 79%)

Follow steps 1-3 with your real readings (for example weekly 81%; press "Allow" if asked). At "Send" the window stays open and shows
`cli.usage.weekly_stop: weekly usage is 81% (entered), at or above the 79% stop; Claude Code sends stop for this
session`. Nothing starts and no proof D send is used. Press "Cancel": the AI verbs tab then shows "The AI call did not
complete (cli.usage.weekly_stop)". The refusal is in `refusals.jsonl` and the outcome in `outcomes.jsonl` (section 5);
there is no `calls.jsonl` line. The 79% stop is fixed and is not changed for the proof. (Covered by
test_proof_d_cases, weeklyStopRefusalAsTheOwnerClicks, with these exact clicks.)

## 3b. The four live sends (only when the weekly reading is below 79%)

After the weekly reset, or by your decision, follow steps 1-4 once per verb:

1. "Create a song": no scope. Press "Apply" to make the song (or "Cancel result"). The simple page's Create also
   comes here while Claude Code is chosen.
2. "Ask about the song": optional "Occurrence:". The answer shows with clickable bar links; the song never changes.
3. "Edit the selected bars": "Occurrence:", "Lanes:" (for example KICK,SNARE,HATS) and "Bars:". The preview shows the
   changed notes; "Apply" writes one version; Undo is in the candidate list.
4. "Change the whole song": "Fields:" lists the fields that may change (filled from the sentence). "Apply" writes one
   version.

The window closes when the call ends; the AI verbs tab shows the result or the failure code. A stopped or failed send
still counts, is never resent, and no other AI is used in its place.

## 4. How to stop

- "Cancel" in the send window sends nothing; "Stop" during a send stops it (it still counts).
- The studio stops at 79% weekly usage (`cli.usage.weekly_stop`), pauses at your five-hour limit
  (`cli.usage.five_hour_pause`) and refuses a fifth proof D send (`cli.proof.budget_spent`).
- Untick "Use Claude Code" in Tools > Settings... > AI to turn the route off.

## 5. Where the record, usage and outcome are

All under the studio's data folder, `claude-cli/projects/<song id>/provider/claude-cli/`:

- `calls.jsonl`: one call record per send (names, hashes, the usage readings used, CLI version and flags).
- `outcomes.jsonl`: the verb's outcome per call (applied, answered, declined, cancelled or refused, with the code).
- `replies/call-N.txt`: the raw reply (never archived or committed); `refusals.jsonl`: sends the guard refused.
- `claude-cli/proof-budget.jsonl`: one line per started proof send, never reset.

Then the lead runs `studio proof-d record` on those files and commits only the summary and hashes.
