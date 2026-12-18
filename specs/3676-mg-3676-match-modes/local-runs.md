# MG-3676: local runs on Music's private files (counts and hashes only)

Run 2026-12-17 in slot-2 at the implement commit, using a copy of that build's `midigenesis.exe` and reading Music's
files where they are. No private file and no steps file is committed.

## T012 / SC: hook-legacy-ppq8 reproduces the eight hook maps byte for byte

Input: Music's frozen hook maps, `hookmaps/index.tsv` sha256
`723135700c2ebd15785cdbcad925606e5eacf71a365f44c990454a47096b2fff`. The eight registered steps' `song.mid` from
`ledger/steps.tsv` went through `midigenesis events hook FINAL --map maps/<id>.json --o-sha256 <the map's O sha>`.
The output was printed in hooksurv.py's tab format, with every lost line from `lost_lines`.

Result: the output is **byte-identical** to `hookmaps/surv8.txt` (both sha256
`ac0d11442985379e3111f1d2749993c23ae73332465e1e88e76019e48b938a8d`, 106 lines).

| step | id | occurrences | exact | transposed | lost |
|---|---|---|---|---|---|
| 057-s005 | 057 | 11 | 0 | 0 | 11 |
| 075-s003 | 075 | 8 | 0 | 0 | 8 |
| 076-s008 | 076 | 15 | 0 | 0 | 15 |
| 103-s006 | 103 | 18 | 0 | 0 | 18 |
| 133-s018 | 133 | 9 | 0 | 0 | 9 |
| 137-s025 | 137 | 23 | 0 | 0 | 23 |
| 148-s006 | 148 | 12 | 0 | 0 | 12 |
| 169-s004 | 169 | 1 | 0 | 0 | 1 |
| total | | 97 | 0 | 0 | 97 |

So 0/97 survive, as Music's hooksurv.py found. The review scripts' `hook_survival` equals the product on the planted
cases in cli.events (mapped exact / transposed / lost, map_mismatch, not mapped, no occurrence).

## T016 / SC: old and new matchers side by side on the registered steps

Input: every row of Music's `ledger/steps.tsv` (1032 steps), written as an `events compare` steps file in the
scratchpad (sha256 `7975f9578517a224e78b6eb8c53ece82ead3a7bb783004aa596745a39500e201`). Each row has:

- final: the step's `song.mid`;
- parent: the stored file whose sha256 is the step's `parent_midi_sha256`, or the original MIDI named by the hook maps
  when the parent is O;
- original: the title's O MIDI;
- key map: the F19 r4 map (file sha256 `f080e14eee787a0bc9d8d3a3c1d6e1135931c005c3c6eb3374e335d45c004e37`).

Every parent and O was found. Old = `edit-2tick` v1 (today's pairing), new = `identity` v1. The comparison report
(sha256 `dcba7d013a785e07f8460e1aa160ade1fcc5d8e9b4a9b4b9aeaea23366544c08`) stays in the scratchpad.

Summary: compared 1032, changed 936, failed 0.

| number | steps where old and new differ |
|---|---|
| pairs, unresolved_a, unresolved_b, changed_gross | 903 |
| ambiguous | 454 (steps with any ambiguous group: old 327, new 488) |
| unresolved_new | 108 |
| silent_new | 78 (sum over steps: old 6227, new 5858) |

The decision-140 verdict (any silent_new) differs on 10 steps. On each of them a silent note that edit-2tick pairs to a
parent note becomes unresolved under identity (old silent_new -> new silent_new, old -> new unresolved_new):

| step | silent_new | unresolved_new |
|---|---|---|
| 002-s001 | 3 -> 0 | 18 -> 49 |
| 010-s005 | 1 -> 0 | 0 -> 1 |
| 010-s006 | 1 -> 0 | 0 -> 1 |
| 019-s004 | 3 -> 0 | 0 -> 3 |
| 019-s005 | 3 -> 0 | 0 -> 3 |
| 027-s009 | 1 -> 0 | 0 -> 1 |
| 076-s005 | 1 -> 0 | 0 -> 1 |
| 089-s006 | 1 -> 0 | 0 -> 1 |
| 089-s007 | 1 -> 0 | 0 -> 1 |
| 200-s001 | 1 -> 0 | 0 -> 1 |

The other 68 steps whose silent_new count changes keep their verdict:

027-s010 063-s011 063-s012 067-s005 117-s005 117-s009 120-s004 120-s005 120-s009 120-s010 120-s011 120-s012 125-s005
125-s006 133-s003 133-s004 133-s005 133-s006 150-s004 150-s005 150-s006 150-s010 150-s011 150-s012 150-s013 154-s004
154-s005 154-s006 155-s004 155-s005 155-s006 155-s007 155-s013 155-s014 155-s015 155-s016 155-s017 155-s018 155-s019
161-s003 161-s004 161-s005 165-s003 165-s004 165-s005 165-s006 165-s007 167-s003 167-s004 167-s005 167-s006 172-s002
172-s003 172-s004 172-s005 172-s006 184-s003 184-s004 184-s005 184-s006 184-s007 195-s005 195-s006 195-s007 195-s008
195-s009 195-s013 195-s014

Limits:

- The comparison pairs each final file with O directly (no step-by-step chain) and uses no proven key receipts. Its
  silent numbers are therefore the matchers' difference on one rule input, not the acceptance verdicts recorded in
  the ledger.
- Nothing was replaced. edit-2tick v1 stays the matcher of every verdict; a switch to identity needs its own decision
  with this list in hand.

## Rule hashes (accept.py)

verdict() now writes `category_matcher` and the hook section's `matcher`, so the two rules that hash verdict() change.
All other rules are unchanged, including silent_140, lengths_141 and hook_161: silent_new, silent_with_receipts,
length_check, lead_top_line, hook_survival and pair_events are untouched. Base: e45441f06.

| rule | before | after |
|---|---|---|
| 128-142 | 47f9e17ca0574006e2f98a02639c2abd5059c150b80143d6585d3e135c7f3269 | 6e6dd77c264273f8e206ed13fb0420410d150626808c32e0553ebff0b8e85653 |
| chain_revoked | c06bf6c92f8f96b33273bbbc1beb0ccf1a5531c4c0a174273bce8f5af7619cc3 | 638b614750ffa35d8f7bb70311e14b4b54671995e93610fb3b740608453f0fe6 |
