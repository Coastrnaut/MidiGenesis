# Research: RP-191

## D1. Source of the floor decision
- Decision: steer.md at 844e3741f §5 heading "Owner decisions confirmed 2026-12-10 14:58 EST (13.9: \"all
  recommended\")" and item 1; b136's floor line "Floor 2026-12-10 14:58 EST; RC1 cost exposure: no; facts: none;
  stated 2026-12-10 17:50 EST".
- Rationale: 844e3741f is the commit that recorded the owner's 13.9 selections (commit subject: "owner 13.9
  selections 14:58 EST recorded"); steer §8 B1 item 5 names it "decision 1".
- Alternatives: the 13.9 text at 93335f23b (the proposal, not the confirmation) - used only as background.

## D2. Source of the H1 literals
- Decision: b136-h1-literals.md at 6ea69dd64 (last commit at writing); first-appearance commits 69413b63d (17:50),
  84f69cd64 (18:03 restatement), 374975681 (18:19), 6ea69dd64 (18:23 confirmation).
- Rationale: b136 is the verbatim relay file; rulings-2026-12-10.md is out of bounds for this agent.
- Alternatives: rulings entries 107/113/115/117 - not read (prohibited); their commit subjects are cited only.

## D3. Disposition of amendment 003
- Decision: owner-approved (d85fcbb1f; owner words "Add the guard (Recommended)", PM relay 2026-12-09), corrected by
  research amendment 004 (1bda1bbfc) within that approval.
- Rationale: it is the only disposition with owner words behind it. "Superseded by decision 1" has no owner literal;
  steer 93335f23b lines 735 and 2647 keep the legacy rule "unactivated as a documented alternative" and say a
  superseding funding amendment needs owner selection. The 12-09 ledger audit row ("003 a draft, not in force") is
  stale: it predates the 20:25 EST seal.
- Alternatives: "superseded by decision 1" (rejected: would invent an owner ruling); "rejected" (contradicted by the
  owner's words).

## D4. Hash check method
- Decision: for each file, `git rev-parse <seal>:<path>` vs `git rev-parse HEAD:<path>` vs `git hash-object` of the
  worktree file; sha256 of the HEAD blob; `git log --oneline -- <path> | wc -l` = 1.
- Rationale: blob equality proves no edit after the seal; the main rule's sha256 is also stated in amendment 001
  (2473eaf4...1851) and in round8-amendments-study400.md, so it can be compared with an independent record.

## D5. F0b-4 receipt search
- Decision: `git log --all -i --grep="F0b-4"` and a file-name search for "f0b-4"/"f0b4" receipts outside the holdout.
  At writing: one commit mentions F0b-4 (f01520f51, design v6.1, "1 F0b-4-owed"), no receipt.
