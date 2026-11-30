# Data model: MG-270

- **Step**: (interval in -12..12, rhythm class in -6..6) between notes i-1 and i of a line, using IOI ratio of notes i-2, i-1, i.
- **FingerprintUnit**: 4 consecutive steps of one line (tokens as 8 ints); ordered for set semantics.
- **Occurrence**: track index, first-note start tick, last-note end tick, note ids of the 6 notes.
- **InvariantFingerprint**: map unit -> occurrences (all pitched tracks); `empty()` when no unit.
- **FingerprintComparison**: known flag, similarity (Jaccard), distance (1 - similarity), containmentAinB, containmentBinA, matches (unit, occurrences in A, occurrences in B), disclaimer.
- **ReferencePiece**: name, provenance ("original" | "project:fixture:*" | "project:output:*"), composition.
- **DiversityOptions**: unitSteps = 4, duplicateThreshold = 0.8, coverageK = 1.
- **BatchItemResult**: name, hasFingerprint, nearestIndex (-1 unknown), nearestDistance, duplicateOf (-1 none), nearestReference name, nearestReferenceDistance.
- **BatchDiversityReport**: items, duplicateRate (+known), meanNearestDistance, minNearestDistance (+known), coverage (+known), coveredReferences, disclaimer.

Validation: provenance outside the accepted set -> `originality.unapproved_reference`; unitSteps < 1 or threshold outside (0, 1] -> `originality.bad_options`.
