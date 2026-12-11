# RP-219 deviation 002: check fixes, before any call

Date: 2026-12-10 (EST). Status: dated deviation note, written before any prompt slot was filled and before any call.
Doc-only research record.

- Applies to: `after-t6/rp-219-local-qwen-formats.md` (byte-identical at e5f633a17, blob sha256
  e8061cd3e5b9bd6ef6d5669d2651c7c1bf67aba003c5fe51e600d805e9590692) and its deviation 001 (commit 848405f37, blob
  sha256 b4c79f9f6c9f74ccd9e32a756eb71da81cbb958d650047389a918b1d9ebfe8b5).
- Findings from: `after-t6/check-rp208-222-deviations.md` (non-writer check, commit 90689f6ae, blob sha256
  c3d67b8504c1280277ee806b78f7d8aad9788b5185ed39975f1630e22bbe28f9), §3 and §4 (K-4).
- Precedence: where this note differs from deviation 001 or the protocol, this note governs. Neither is edited.
- Written by a research writer agent who wrote neither the protocol, deviation 001 nor the check. Outcome-blind: no
  rulings file, cells file, MidiGenesis-out content, lane log, run folder or output, or per-prompt result of RC1, T1 or
  any DEV run was opened, and no held-out path was opened, listed or searched. No model was called. Nothing was built
  or sent. 0 USD.

## 1. Fixes

### K-4 (minor): the DEV list must predate the protocol

Added to deviation 001's 219-1, step 1. The DEV tuning prompt list is accepted only if one of these holds:

- the commit the lead names is e5f633a17 or an ancestor of it; or
- the file's blob sha256 at the named commit equals its blob sha256 at e5f633a17 (the file is unchanged since then).

Otherwise the list is refused, no id is taken from it, and all 12 slots take the fixed briefs N1-N12 in order. This
stops the list from being reordered or rebuilt after RC1 or T1 results were known, which would make "the first 12 in
file order" a choice in disguise.

The Report states how many of the 12 slots are fallback briefs (0 to 12) and, if the list was refused, which test it
failed.

### Renumbering: the filled-slot note becomes deviation 003

Deviation 001 (219-1 step 4, and X-1 item 3) reserved the file name `rp-219-local-qwen-formats-deviation-002.md` for
the filled §4 slot table. This note takes number 002, because the check asked for these fixes "in deviation 002, before
the first call". So:

- the filled slot table (12 slots, each with its id or brief and its source line, plus the line that the person applying
  the rule had not seen any per-prompt result of RC1, T1 or any DEV run) is committed as
  `rp-219-local-qwen-formats-deviation-003.md`, before the first call, and it also records the K-4 test result;
- that deviation 003 commit is the protocol sha, in place of "the deviation 002 commit" in deviation 001;
- the Report header (deviation 001's X-1) names, in order: the protocol draft at e5f633a17, the deviation 001 commit,
  this deviation 002 commit, the deviation 003 commit (the protocol sha), and every later dated deviation, each with its
  blob sha256.

## 2. Deadlines

| Item | Deadline |
|---|---|
| K-4 test and its result | in deviation 003, before the first call |
| Filled slot table (deviation 003) | before the first call |

## 3. Disposition table

| Check item | Severity | Disposition | Where fixed |
|---|---|---|---|
| K-4 | minor | fixed: DEV list commit at or before e5f633a17, or blob unchanged since; otherwise all 12 slots are N1-N12; fallback count reported | §1, K-4 |
| (follow-on) deviation number clash | minor | fixed: the filled slot table becomes deviation 003, which is the protocol sha | §1, renumbering |

Counts: 2 items (1 check item, 1 follow-on); 2 fixed; 0 deferred; 0 rejected.
