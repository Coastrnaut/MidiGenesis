# Data model: MG-2520 part 1

**CostAttribution**: reportedMicros/reportedAttempts (cost source `estimate`), reservedMicros/reservedAttempts
(`reserved_estimate`), unknownAttempts (`unknown`), completed (state completed, empty failure code, not released),
perCompletedMicros (optional; floor((reported + reserved) / completed); absent with 0 completed), lowerBound
(unknownAttempts > 0), line (Clarifications format).
