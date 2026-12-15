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

## 2. The four sends (sentences written down by the PM beforehand)

Open View > Panels > Composer session (the "AI composer" panel) and choose its "AI verbs" tab. For each send:

1. "Verb:" choose the verb, type the sentence in "Sentence:", set the scope (below), press "Prepare send...". A
   question appears first when the sentence is unclear: pick a choice and press "Answer".
2. Press "Send". The "Send to Claude Code (subscription)" window shows the exact text (size, SHA-256), model, version
   and "Proof D sends left: N". Type the five-hour and weekly usage Claude Code shows now (`/usage`), press "Use these
   readings", then "Send". The first send of a song asks "Allow Claude Code (subscription)?": press "Allow".
3. The window closes when the call ends; the AI verbs tab shows the result, or the failure code if the call failed.

The four sends:

1. "Create a song": no scope. Press "Apply" to make the song (or "Cancel result"). The simple page's Create also
   comes here while Claude Code is chosen.
2. "Ask about the song": optional "Occurrence:". The answer shows with clickable bar links; the song never changes.
3. "Edit the selected bars": "Occurrence:", "Lanes:" (for example KICK,SNARE,HATS) and "Bars:". The preview shows the
   changed notes; "Apply" writes one version; Undo is in the candidate list.
4. "Change the whole song": "Fields:" lists the fields that may change (filled from the sentence). "Apply" writes one
   version.

A stopped or failed send still counts, is never resent, and no other AI is used in its place.

## 3. How to stop

- "Cancel" in the send window sends nothing; "Stop" during a send stops it (it still counts).
- The studio stops at 79% weekly usage (`cli.usage.weekly_stop`), pauses at your five-hour limit
  (`cli.usage.five_hour_pause`) and refuses a fifth proof D send (`cli.proof.budget_spent`).
- Untick "Use Claude Code" in Tools > Settings... > AI to turn the route off.

## 4. Where the record, usage and outcome are

All under the studio's data folder, `claude-cli/projects/<song id>/provider/claude-cli/`:

- `calls.jsonl`: one call record per send (names, hashes, the usage readings used, CLI version and flags).
- `outcomes.jsonl`: the verb's outcome per call (applied, answered, declined, cancelled or refused, with the code).
- `replies/call-N.txt`: the raw reply (never archived or committed); `refusals.jsonl`: sends the guard refused.
- `claude-cli/proof-budget.jsonl`: one line per started proof send, never reset.

Then the lead runs `studio proof-d record` on those files and commits only the summary and hashes.
