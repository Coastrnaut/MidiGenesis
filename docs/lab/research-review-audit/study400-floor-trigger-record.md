# Owner floor and funding-trigger record for the 400 USD study (RP-191)

Date: 2026-12-10 (EST). Author: research. Research ledger feature RP-191, spec `specs/rp-191-floor-funding-trigger-record/`.
This record closes B1 item 5 of steer.md §8 ("the owner's floor record (decision 1)") on the research side and is an
input to the H1 lock of the study design (RP-190).

Scope: it quotes owner words and checks sealed files. It adds no owner literal, edits no sealed, frozen or
registration-listed file, and prices nothing. It is outcome-blind: no run output, cells file, MidiGenesis-out folder or
rulings-2026-12-10.md was read to write it, and no holdout path was opened or searched.

Sources (all read with `git show` at the named commit):

| Source | Commit | Used for |
|---|---|---|
| docs/lab/engineering/steer.md | 844e3741f (2026-12-10 15:00 EST, "owner 13.9 selections 14:58 EST recorded") | floor, decision 1, B1 item 5 |
| docs/lab/engineering/steer.md | 93335f23b (13.R1-13.R12 exchange preserved) | status of the legacy trigger rule (lines 735, 2647) |
| docs/lab/research-review-audit/agents-1210b/b136-h1-literals.md | 6ea69dd64 (last commit at writing, 18:23 EST) | H1 literals |
| docs/lab/research-review-audit/study400-funding-triggers*.md | sealing commits in section 3 | sealed rule and amendments |

## 1. The owner floor (decision 1)

Owner words: the 13.9 selection "all recommended", 2026-12-10 14:58 EST, PM session. steer.md at 844e3741f records the
confirmed decision as follows (verbatim, §5 heading and item 1):

```
## 5. Owner decisions confirmed 2026-12-10 14:58 EST (13.9: "all recommended")

1. **Study floor: n_G ≥ 100 pairs, 120 preferred,** dated now, before any pricing.
   - 100 pairs needs U ≤ 1,500,000 micro-USD; 120 needs ≤ 1,250,000.
   - No waiver after pricing. If no GEN path fits, the study is a no-go: a new prospective design or the money is retained.
```

steer.md §8 (same commit) names this "decision 1": B1 closes only with, among others, "5. the owner's floor record
(decision 1)."

The H1 floor literal (b136, recorded 17:50 EST) dates the same floor and its exposure statement:

```
Floor 2026-12-10 14:58 EST; RC1 cost exposure: no; facts: none; stated 2026-12-10 17:50 EST
```

Two arithmetic statements exist and are kept apart, each with its own condition. This record does not choose between
them; RP-190 owns the arithmetic.

- steer §5 item 1 (before X and r were set): 100 pairs needs U ≤ 1,500,000 micro-USD; 120 needs ≤ 1,250,000.
- b136 "Effects on the design" (after the owner set X = 60 USD and r = 2 at 17:50): "With X 60 and r 2, n_G is 100 at
  U <= 1,293,103 micro-USD and 120 only at U <= 1,102,941".

## 2. H1 literals (verbatim from b136 at 6ea69dd64)

Relay route for every line: the owner's answers in the PM session, relayed verbatim by the PM. The owner's option
labels for packet b132 (b199e6f17), 17:50 EST: item 1 "(d) X $60, 2 rounds (Rec.)"; items 3-9 and 11 "Accept all
(Rec.)"; items 2 and 10 "No cost facts known".

| Id | Literal (verbatim) | EST time | First commit | Status |
|---|---|---|---|---|
| H1-01 | `X = 60000000 micro-USD; set 2026-12-10 17:50 EST; before F0b-4 price receipt: yes` | 17:50 | 69413b63d | in force |
| H1-02 | `Dev pot = F8, s = 8, r = 2 (option d); recorded 2026-12-10 17:50 EST` | 17:50 | 69413b63d | in force |
| H1-03 | `X exposure: yes; facts: O 48.68 USD for 80 songs, P1 about 1 USD per song (exploratory, PM session 15:58 and 17:43); restated 2026-12-10 18:03 EST` | 18:03 (owner choice "Restate: yes, costs known (Rec.)") | 84f69cd64 | in force; supersedes H1-03s |
| H1-04 | `Content refusal = assigned-policy failure, Q = 0, no repair; recorded 2026-12-10 17:50 EST` | 17:50 | 69413b63d | in force |
| H1-05 | `K = 3 (both arms); recorded 2026-12-10 17:50 EST` | 17:50 | 69413b63d | in force |
| H1-06 | `Clustering = no; recorded 2026-12-10 17:50 EST` | 17:50 | 69413b63d | in force |
| H1-07 | `Onset rule = yes (§4: each aligned 8-bar span 1-8, 9-16, 17-24, 25-32 has >= 1 note-on, velocity > 0; held notes do not count); recorded 2026-12-10 17:50 EST` | 17:50 | 69413b63d | in force |
| H1-08 | `V3-2 = GEN, conditional on F0a-1/F0b census; confirmed 2026-12-10 17:50 EST` | 17:50 | 69413b63d | in force |
| H1-09 | `Extension = option A (descriptive, never promoted); confirmed 2026-12-10 17:50 EST` | 17:50 | 69413b63d | in force |
| H1-10 | `Retry = none, pilot and main; spend or key refusal = stop, no key-switch rerun; confirmed 2026-12-10 17:50 EST` | 17:50 | 69413b63d | in force |
| H1-11 | `Floor 2026-12-10 14:58 EST; RC1 cost exposure: no; facts: none; stated 2026-12-10 17:50 EST` | floor 14:58, stated 17:50 | 69413b63d | in force |
| H1-12 | `N = 3 (both arms); confirmed 2026-12-10 17:50 EST` | 17:50 | 69413b63d | in force |
| L2 | `L2 = "Accept as proposed (Rec.)": label Exploratory; statistics reviewer = a fresh independent Claude review session with no access to the design's writers, named before the freeze; its hash published before the first paid pilot send; recorded 2026-12-10 18:19 EST` | 18:19 | 374975681 | in force |
| L3 | `L3 = "Accept as proposed (Rec.)": custodian = a fresh PM-started session, owner fallback; PM holds the salt; recorded 2026-12-10 18:19 EST` | 18:19 | 374975681 | in force |
| L6 | `L6 = "Newest Opus, effort medium": exact model id pinned at the freeze; effort medium; recorded 2026-12-10 18:19 EST` | 18:19 | 374975681 | in force |
| L6-c | owner confirmation "Keep medium" (b136 history: "the owner confirmed L6 ("Keep medium") after b149 explained that medium keeps n_G 100 but raises the G1 and dev no-go risk"; "Option (d) stands") | 18:23 | 6ea69dd64 | in force (confirms L6) |
| H1-03s | `X exposure: no; facts: none; recorded 2026-12-10 17:50 EST` | 17:50 | 69413b63d | **superseded** by H1-03 at 18:03 |

Count: 1 floor quote (section 1) + 15 literal lines + 1 confirmation = the 16 floor and H1 lines plus the 18:23
confirmation of SC-001; the superseded line appears once, labelled. Research's exposure note beside H1-03 and H1-11
stays in b136 and is not repeated here.

## 3. Sealed trigger rule T1-T6 and amendments: hashes unchanged

Each file was checked three ways: blob id at the sealing commit (`git rev-parse <seal>:<path>`), blob id at HEAD and
blob id of the worktree file (`git hash-object`). All three are equal for every file, and each file has exactly one
commit in its history, so none was edited after its seal. sha256 is of the committed blob.

| File (docs/lab/research-review-audit/) | Role | Owner words or authority | Sealing commit (EST) | Blob (seal = HEAD = worktree) | sha256 |
|---|---|---|---|---|---|
| study400-funding-triggers.md | rule T1-T6 | "Approve both (Recommended)" (2026-12-09, PM relay) | aa9786350 (12-09 20:02) | a49c58271a646737e96a3c094a20f1c430352ad3 | 2473eaf43e3e1dfbc513907f6d7c4702b04a907cab9a2a119f75d6e7dc171851 |
| study400-funding-triggers-amendment-001.md | pilot cap 28 USD | "Raise the pilot cap to $28 (Recommended)" | 35c4038c3 (12-09 20:10) | eb58cf184d1427b1a551a02c0998869c144bac64 | c0b6127e303f19c407bcff674a9b90863084d63085513c0d94206672757b30d8 |
| study400-funding-triggers-amendment-002.md | pilot design (f) | research ruling | cee7b2dd0 (12-09 20:12) | cd02deefe62bfe52718dd0c9b08366b2c1a0769f | 7196e8805e41a6d12957ffd95bd8a3b41791c0baed785442d83a90bca63bee94 |
| study400-funding-triggers-amendment-003-draft.md | draft of 003 | none (draft, "needs owner approval") | ebbacb814 (12-09 20:21) | 8132d1256695494d33c42046db79323dd4366737 | 2b8003391cf790364647abc111dd69087331fbb370857e1153cc9c5ab821c574 |
| study400-funding-triggers-amendment-003.md | D-step guard | "Add the guard (Recommended)" | d85fcbb1f (12-09 20:25) | 33d657739e9fda651122f7dc426bfc1462ea30e5 | 14075d15219c97142698271fa2ec9fa3d45cc1a6d3ca341cc6fe2f22f40e023d |
| study400-funding-triggers-amendment-004.md | research corrections to 003 | research, within the owner's 003 approval | 1bda1bbfc (12-09 20:26) | 398ad0a11caf63492e83881ae41519504f98185d | 8127b27854c0ead0a5e8b63bacd7380de2f085c6421777fa6d75413f3ad97176 |

Independent cross-check: the rule's sha256 equals the value stated in amendment 001 ("2473eaf4...1851" in full) and in
round8-amendments-study400.md.

## 4. Disposition of amendment 003

**Disposition of amendment 003: owner-approved.** Source: study400-funding-triggers-amendment-003.md, sealed at
d85fcbb1f on 2026-12-09 20:25 EST, with the owner's words relayed verbatim by the PM session: "Add the guard
(Recommended)". Research amendment 004 (1bda1bbfc, 20:26 EST) corrects 003 within that approval and governs where the
two differ. The 003 draft (ebbacb814) is the unsealed text that 003 replaced; it was never in force.

Not chosen: "rejected" (contradicted by the owner's words) and "superseded by decision 1" (no owner literal says so;
using it would create an owner ruling).

Stale note: the research ledger audit of 2026-12-09 (ledger-audit-2026-12-09.md, RP-191 row) says "003 a draft, not in
force". That row was written before the 20:25 EST seal and is out of date. The audit file is not edited.

### Research's reading of T1-T6 against decision 1 (not an owner literal)

The sealed rule and amendments 001-004 decide funding for the legacy paid family (arms S, W, S-nolock and D). The
steering exchange keeps that design "unactivated as a documented alternative" and says a "prospective superseding funding
amendment" is adopted "only after owner selection" (steer.md 93335f23b line 735; also line 2647: "Keep legacy study and
registered funding unchanged"). The GEN vs P+ study (design v6.x) therefore does not take its go/no-go from T1-T6. Its
floor is decision 1 (section 1), with B1 (steer §8) and the H1 literals (section 2) around it. No owner words yet
supersede the sealed rule by name; until they do, the rule and its amendments stay sealed and unedited, and this
reading is research's, open to the owner.

## 5. Order against the F0b-4 price receipt

Search at writing (2026-12-10, about 19:00 EST), outcome-blind and read-only: `git log --all -i --grep="F0b-4"` over
every branch, and a file-name search of the tracked tree for F0b-4/F0b4 receipt files. Result: no F0b-4 price receipt
exists. The only commit naming F0b-4 is f01520f51 (design v6.1, "1 F0b-4-owed"), which is a design text, not a
receipt. The receipt is engineering's B1 item 1 (alloc row B1, MG-1152), not yet produced.

The committer (research lead) repeats the same search immediately before committing this record and logs the result in
`specs/rp-191-floor-funding-trigger-record/status.md`. If a receipt exists by then, the record is committed with a
dated line saying so, and SC-004 is reported as not met. Nothing is back-dated.

## 6. Open items

- The owner has not said in words whether the sealed T1-T6 rule (with 001-004) is superseded for the GEN vs P+ study.
  Research's reading is in section 4; a superseding amendment needs owner selection (steer 93335f23b line 735).
- B1 items 1-4 (F0b-4 receipt, ST d* re-run, same-ceiling mock, decision-table hash) are outside this record (RP-201,
  engineering MG-1152 and MG-1147).
- The commit-time check of section 5 belongs to the committer.

## Change log

- 2026-12-10: created (RP-191).
