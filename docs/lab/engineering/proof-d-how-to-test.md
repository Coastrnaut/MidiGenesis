# Proof D: how to test the Claude Code route in the studio

For the owner (or the person the owner names). Only you make the four live sends; no agent sends anything. The full
rules are in docs/lab/engineering/reports/proof-d-protocol.md.

## Before you start

- Claude Code is installed and signed in on this computer with your subscription.
- No API-key variable (such as `ANTHROPIC_API_KEY`) is set; otherwise every send is refused with `cli.api_key_source`.
- The captured cases pass (`proof_d: 24/24 cases, round_trip: 2/2, real_calls: 0`) and the PM has given the GO.

## 1. Choose Claude Code

1. Open the studio (`midigenesis_studio`) and your proof D project.
2. Open Settings > AI. In "Claude Code (subscription)" tick "Use Claude Code (subscription) for the studio's AI
   actions". The studio looks for `claude` and shows "Found Claude Code <version>". If not found, type the program's
   full path and press "Find Claude Code".
3. Type the model id (a full id starting with claude-; the studio has none built in), leave "Pause at five-hour usage" at 95% (or lower), set "Proof run" to "proof D", press Apply.
4. The status bar reads "AI: connected, Claude Code (subscription) <version>, <model>".

## 2. Each send: consent, preview, usage

Start a verb from the AI menu (Create, Ask, Section edit, Global change; added by MG-3589). Before anything is sent,
the "Send to Claude Code (subscription)" window shows the exact text to be sent (with its size and SHA-256), the model
and CLI version, the calls left ("Proof D sends left: N") and two usage boxes. Type the five-hour and weekly
percentages Claude Code shows now (`/usage`), press "Use these readings", then Send. A reading is valid for 10 minutes
and never after a send, so enter new readings before every send.

The first Send in a project asks "Allow Claude Code (subscription)?"; press Allow. Consent is per project, CLI version
and model; Settings > AI > "Withdraw consent" takes it back.

## 3. The four live sends (one sentence per verb, written down by the PM beforehand)

1. Create: a new song from one sentence. You see a preview of a new project; Apply makes it, Cancel makes nothing.
2. Ask: a question about the open song. You see the answer with clickable bar references; the song does not change.
3. Section edit: one change to one section on chosen lanes. You see before and after bars and the changed notes;
   Apply writes one new version, Undo returns to the earlier one.
4. Global change: one change to named fields across the song. You see the affected ranges; Apply writes one version.

After each send the window says "Call N finished" or "Call N failed (code)". A failed or stopped send still counts,
is never resent, and no other AI is used in its place.

## 4. How to stop

- Cancel before Send sends nothing; Stop during a send stops it (it still counts as one of the four).
- The studio stops by itself at 79% weekly usage (`cli.usage.weekly_stop`), pauses at your five-hour limit
  (`cli.usage.five_hour_pause`) and refuses a fifth proof D send (`cli.proof.budget_spent`).
- Untick "Use Claude Code" in Settings > AI to turn the route off.

## 5. Where each call's record is saved

- Call records (names and hashes only): `<project folder>/provider/claude-cli/calls.jsonl`.
- Raw reply of call N: `<project folder>/provider/claude-cli/replies/call-N.txt` (never archived or committed).
- Refusals: `<project folder>/provider/claude-cli/refusals.jsonl`.
- Proof budget (one line per started proof send, never reset): `claude-cli/proof-budget.jsonl` beside the AI settings.
- The lead then runs `studio proof-d record` and commits only the summary and hashes
  (docs/lab/engineering/reports/proof-d-record.md).
