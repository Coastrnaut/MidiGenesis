# Data model: RP-167

- **Snapshot**: commit (hash, committer time ISO), features {id: (state, attempts, source_revision, run_id of first check)}.
- **Transition**: feature id, commit, from_state, to_state, attempts_before, attempts_after. A reopen is a transition from `pass` to a non-pass state.
- **FeatureRecord**: id, round (by number: 302-581 R3, 582-611 R4, 612-643 R5), attempts (final), start (time, source), first_pass (time, commit), passes (list of commits where attempts rose while in pass or re-entered pass), cause (primary, secondary[], reference).
- **MergeRecord**: hash, subject, parents, conflicted (bool), files [].
- **CommitClass**: name, count, examples [hash].
- Validation: cause totals = number of multi-attempt Round 3-5 features; every list entry has a hash or an MG ID.
