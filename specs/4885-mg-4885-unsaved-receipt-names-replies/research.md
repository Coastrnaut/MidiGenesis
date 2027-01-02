# Research: MG-4885

## R1 Which files are kept replies

- Decision: `reply.txt`, then `reply-N.txt` (N >= 1) in number order, each only when it exists and can be read.
- Rationale: the runner stores exactly these as answer texts (factory_run.cpp store("reply.txt") and the per-reply files for a
  continued or limited answer, about :1434 and :1531). joined.txt, joined-part.json and stream.jsonl are not answer texts of their own
  or are named by MG-1373 and MG-4725.
- Alternatives: every file of the attempt folder (rejected: names files that are no answer); reply.txt only (rejected: Music's item
  names reply-N.txt).

## R2 Where the words live

- Decision: one function in factory_cells.cpp builds the next action; the three sentences are three constants beside it.
- Rationale: the owner's answer to MG-4725's wording changes them in one place (spec FR-005); MG-4725 may later move them into its
  own table, and the function stays the caller's single point.
- Alternatives: inline strings in recoverSending and cellStates (rejected: two copies that drift).

## R3 What MG-1373 FR-007 keeps

- Decision: state, class, code, spend, event and record stay; only `next_action` changes and `kept_files` is added.
- Rationale: the lead's ruling on Music's item 1 (2026-12-25): FR-007 stays, the new spec names what it changes.

## R4 A note written before this feature

- Decision: an existing note is read as written (no rewrite); its next action stays the old one.
- Rationale: MG-3675 FR-005 and MG-1373: notes are written once. A person sees the new words on the next crash.
