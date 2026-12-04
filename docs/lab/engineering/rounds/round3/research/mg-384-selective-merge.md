# MG-384 Selective merge: research notes

Round 3 research note (one file per feature). New source S732 is registered in docs/lab/engineering/research/sources.json and
docs/lab/engineering/research/source-register.md (read live on 2026-12-01, read-only page fetch). Claims are paraphrased. Nothing was
downloaded or committed.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S732 | git-merge-file documentation | DESCRIPTION; OPTIONS | A three-way merge applies the changes from the common base to the other version onto the current one; where both sides changed the same lines the conflict is marked and counted; options can resolve conflicts automatically in favour of one side or by union. | Applying only changes made since the common ancestor, and stopping on items changed on both sides, keeps every independent edit and never overwrites the person's work. | Automatic side-wins (rejected for conflicts by the plan). | `core.workspace_selective_merge_standalone` |

## Design summary

`stageMerge` finds the nearest common ancestor of the target head and the incoming version (MG-377), reads the three
verified versions and calls `mergeEnvelopes`, a pure three-way merge by identity (MG-383): tracks (header fields;
removal only when the current track is unchanged), notes in scope (tracks and a tick region), chords and sections in the
region when asked, constraints when asked. Incoming-only changes are taken; current-only and identical changes kept;
changes on both sides become conflicts with base, current and incoming values (current kept); incoming changes to
material locked in the current version are lock conflicts; plans are never merged; notes created independently on both
branches with the same ID are renumbered. `commitMerge` is the person's compare-and-commit of exactly the staged
envelope (kind merge, incoming version as second parent, merge decision), refused while conflicts remain.

## Limits

Line-based tools are only an analogy: musical identity replaces lines. Chords and sections use position identity.
Region locks are honoured for notes, chords and controller lists; a final lock check refuses anything else. The studio
surface is MG-385.
