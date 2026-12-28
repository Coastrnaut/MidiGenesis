# Research

**R1 One commit.** Decision: `CandidateStoreOptions` gets an optional function that writes into the open transaction, like
`ws::TransactionHook` (MG-561) for approvals. Rejected: a repair when a song is opened (writes without the person's wish, and has
to guess the origin); link before child (a link to nothing after a stop).

**R2 The version on the draft branch** is stored in a commit of its own before that, for every candidate. The store already takes
such a leftover up again on a repeat (MG-363). Not changed.

**R3 Recognising an unlinked correction.** A link names original, child and request, a candidate names none of them. What a
correction leaves behind is its maker (for example `native-correction:transpose`) and its time, never earlier than its
request. The panel stores both with the same time. So: no link, same maker, no `edited_from`, and a request without a link on the
same original that isn't later.

**R4 Reusing a request.** `requestCorrection` compares original and instruction (its hash). The request of a saved revision is
named in `revision.request`, and each revision needs its own, so these are left out. The oldest is taken: in older songs that
is the one the unlinked child was made for.

**R5 A store failure in tests.** `MemoryWorkspaceStore::failNextCommitForTest` and `failCommitAfterForTest(n)` exist (MG-4109):
the n-th commit fails and nothing of it is stored. `reportNextCommitFailedForTest` stores and reports a failure. No program
change is needed to cause a failure.
