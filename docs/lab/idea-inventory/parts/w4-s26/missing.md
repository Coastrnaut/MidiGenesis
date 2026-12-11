# w4-s26 missing and partly-done ideas (24 literature review files at f91f77541)

Nine ideas are missing and eighteen are partly done. They are grouped by theme below. Most repeat earlier inventory rows, and each row in ideas.tsv cites the row it duplicates.

## Studies not yet run
- R-IDEA-22608, R-IDEA-22633 (missing): no study measures how generated parts relate to each other (onset alignment, chord agreement between parts) against a shuffled-pairing baseline and real music.
- R-IDEA-22621, R-IDEA-22636 (missing): no study shows that an LLM plan plus a procedural realiser beats LLM-only output. The only listening test used hand-picked pieces and no significance test.
- R-IDEA-22622 (missing): brief adherence has not been measured as constraints pile up. Per-constraint pass rates hide the much lower rate at which all constraints hold together.
- R-IDEA-22617 (partly done): no study tests whether reviewing the plan before notes exist catches wrong targets in music.
- R-IDEA-22619 (partly done): there is no music study comparing correction by self-critique with correction by a sound external checker.
- R-IDEA-22623, R-IDEA-22638 (partly done): scoped edits and locks exist, but bounded edits have not been compared with whole-project rewrites on music.

## Adherence and brief reading
- R-IDEA-22612 (partly done): adherence checks live in test tools. The product does not yet score the key heard in the notes against the declared key.
- R-IDEA-22618 (missing): a tempo written in another beat unit (75 BPM per eighth note) is not treated as the same tempo (150 BPM per quarter note).
- R-IDEA-22620 (missing): checks are not labelled as surface checks (decided exactly) or analysis-dependent checks (key, chords).
- R-IDEA-22632 (partly done): genre tempo ranges are soft now. The hand-set ranges have not been checked against tempo corpora, and handling should be confirmed to match in every component.
- R-IDEA-22635 (partly done): tempo and unknown-genre defaults are announced. There is no general detector for ambiguous wording in briefs.

## Edits, export and sound
- R-IDEA-22624 (partly done): there is no diff outside the target after a model-written edit unless a region lock is set.
- R-IDEA-22625 (partly done): MusicXML export does not write dynamics markings derived from note velocities.
- R-IDEA-22634 (partly done): the album palette check compares GM program numbers and is not tied to a declared renderer or SoundFont.

## Provider robustness and failure records
- R-IDEA-22600 (partly done): the save path has not been crash-tested on storage that drops or reorders flushes.
- R-IDEA-22603 (partly done): there is no single list of automatic resends of billed calls, and no decided durable retry policy.
- R-IDEA-22629 (partly done): provider capabilities are declared but not backed by empirical probes per model version.
- R-IDEA-22630 (partly done): there is no single closed failure scheme that separates provider failures, format failures and task failures.

## Search and optimisation
- R-IDEA-22605 (partly done): the MCP evolve.search default budget cannot fill a five-objective front.
- R-IDEA-22631 (partly done): no optimiser watches an independent measure that it does not optimise, which would guard against over-optimisation.

## Literature and paper tooling
- R-IDEA-22602 (missing): integrate.py does not flag a stale verdict_proposed or a link that lacks a source URL.
- R-IDEA-22607 (partly done): paper status phrases for MG ids are not checked against the ledger automatically.
- R-IDEA-22637 (partly done): no validator checks literature directness labels against a fixed vocabulary.
