# RP-222 deviation 001: red-team fixes, before any case ran

Date: 2026-12-10 (EST). Status: dated deviation note, written before any leg ran and before any receipt was filled.
Doc-only research record.

- Applies to: `after-t6/rp-222-reproduction-tracks.md` at commit e5f633a17 (first committed there), blob sha256
  b5c46ad928b0124987436780b37113b5e52cd9cc7c51c54194e08c87a5a8f60e.
- Findings from: `after-t6/review-rp208-222.md` (non-writer review) at commit 06d7ba7b4, blob sha256
  62b56bb57a5c0032edf1fd980910ae2166b31dfba363fefee313cd2e1acfcd76, §9 (222-1..222-5) and §10 (X-1).
- Precedence: where this note and the protocol differ, this note governs. The protocol is not edited. A later change
  is deviation 002, dated, committed before the leg it governs.
- Outcome-blind: the author did not open rulings-2026-12-10.md, any cells file, MidiGenesis-out, any lane log, any
  reproduction output, run folder or result file, and opened, listed or searched no held-out path. Nothing was built,
  run or sent. 0 USD. The two source files of 222-2 were hashed from their committed blobs only.

## 1. Fixes

### 222-1 (major): a fourth outcome label, `failed`

Engineering is adding a `failed` outcome label to MG-1162. Rules 5 and 6 read:

- Rule 5: the outcome label is exactly one of `exact`, `tolerance`, `failed`, `unavailable`, as MG-1162 emits it.
  Research never edits it.
- Rule 6, added case: `failed` applies when the leg ran unpatched with all its inputs and at least one compared entry
  is `failed (causes)` or `not reproduced (reason)`. `unavailable` keeps its meaning (the leg did not run, needed a
  patch, lacked its inputs, or was stopped under 222-5).
- `label conflict` is reserved for a true mismatch between the emitted label and rule 6 (for example `exact` emitted
  while an entry is `reproduced within tolerance`). A leg that ran and failed and is emitted as `failed` is not a
  conflict.
- No receipt is filled until MG-1162 emits all four labels. Added blocker: MG-1162 with the `failed` label (owner:
  engineering lead).

### 222-2 (major): REV-13 and reproduction-rules.md pinned

Tolerances, units, causes and verdict names (rule 7) are those of these two files at these pins:

| File | Commit | Blob sha256 |
|---|---|---|
| `docs/lab/research-review-audit/rev13-reproduction-plan.md` (REV-13) | e1a3f60dcb6afa31989a3e445452051e86a830d7 | e2d8eb6c5cd40254cb8e4c1aec76f3bd0d303277870da1e448b3e8bcecccd9c4 |
| `docs/lab/paper/v2/reproduction-rules.md` | 01c45bfe0c1d2ee1a04839363761638f4f4ab3c5 | 5291a33caf105082dac02b1cc24dc08fd134a3f3464ad32731d7a0bddb6e9a6a |

Each pin is the last commit that changed the file at the time of writing, and the blob sha256 is of the committed
file. A later change to either file does not apply to RP-222 unless a dated deviation adopts it before any receipt is
filled; research re-checks both blob hashes before each leg's review.

### 222-3 (minor): the independence label and who judges it

Research reports MG-1162's `independent (verified)` origin label under the name "independent build (verified), same
team". It is given only when two documents are present and hashed in the receipt: (1) the macOS build log of an
unpatched build of 3190b5597e03c27e7654af6060f7b9c455e4675c, and (2) the host record of the macOS machine (OS
version, toolchain version, hardware). The reviewer is the research lead (research session), who did not run the
build. Without both documents the leg is `same-team cross-platform (independence not verified)`.

### 222-4 (minor): the link between cddd8b152 and 3190b5597

Added to rule 2: "Commit cddd8b152 records the sha256 and size manifest of the 46 files of the frozen bin-root
release folder, whose binaries were built from 3190b5597; W's SHA is therefore 3190b5597 plus the sha256 of that
manifest."

### 222-5 (minor): time bound, stall rule and a `unavailable` W

- Time bound per leg, from its first logged step: W, A-L1, A-L2, M-L1, M-L2 24 hours wall clock; A-L3 and M-L3
  (re-execution of the offline entries) 72 hours.
- Stall rule: no new line in the leg's log for 2 hours means stalled. A leg over its bound or stalled is stopped; its
  outcome is `unavailable (stopped: time bound)` or `unavailable (stopped: stall)`, and entries already compared are
  listed in the receipt.
- Order (rule 8): a leg whose outcome is `unavailable`, once its receipt is filled and reviewed by research, counts as
  "filled and reviewed" (or "reported"), so the next legs may start. This holds for W before the Linux legs and for
  A-L1..A-L3 before the macOS legs.

### X-1 (minor, cross-cutting): Report header commit rule

Each receipt's header names: (1) the protocol base, commit e5f633a17 with the protocol's blob sha256 above; (2) the
commit that adds this note, with this note's blob sha256; (3) every later dated deviation commit with its blob sha256.
No edit to the protocol or to any deviation note is allowed between the last of these commits and the first receipt;
a later change is a new dated deviation committed before the legs it governs, and receipts already filled keep the
versions they used.

## 2. Disposition table

| Finding | Severity | Disposition | Where fixed |
|---|---|---|---|
| 222-1 | major | fixed in the protocol (four labels; `label conflict` only for a true mismatch); emission deferred to MG-1162, owner engineering lead, which blocks every receipt | §1, 222-1 |
| 222-2 | major | fixed | §1, 222-2: both files pinned by commit and blob sha256 |
| 222-3 | minor | fixed | §1, 222-3 |
| 222-4 | minor | fixed | §1, 222-4 |
| 222-5 | minor | fixed | §1, 222-5 |
| X-1 | minor | fixed | §1, X-1 |

Counts: 5 findings (2 major, 3 minor) plus the shared X-1; 6 fixed (1 with a deferred engineering step); 0 rejected.
