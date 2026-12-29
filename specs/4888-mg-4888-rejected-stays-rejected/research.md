# Research: MG-4888

## Which record does the command write

- Decision: both records in one transaction, the window's first.
- Rationale: every reader of rejections (promotion check, window list, clean-up marks) reads the window's record; an older
  program and the parity check read the command's own one.
- Alternatives considered: only the window's record (an older program would list the proposal as staged and could accept it);
  only a wider check (the task asks for the same record, and the window's list would depend on two kinds for ever).

## Where the check is

- Decision: `refuseRejectedCandidate` stays the only check.
- Rationale: staging and storing of every promotion call it (`candidate_promotion.cpp` twice, `service.cpp` for every
  commit with a promote decision), so window, both command lines, the assistant and collaborative drafts share it.
- Alternatives considered: a check per door (four places that can drift apart, the fault of today).

## A damaged record

- Decision: the kind decides for the promotion check and for the lists; the reason of a damaged record stays empty.
- Rationale: failing closed cannot put refused music into the song; the person sees the refusal's cause and can withdraw it; no text is invented.
- Alternatives considered: ignoring damaged records everywhere (lets a rejected version through).
