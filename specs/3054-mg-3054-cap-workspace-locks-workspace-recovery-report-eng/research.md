# Research: MG-3054

## R1 Head check
- Decision: read the branch record fresh through `WorkspaceService::branches()` and compare its head to the scan's head id.
- Rationale: the open passes a knownHead that the scan may reuse; the report must not trust it (clarification).

## R2 Content check
- Decision: `envelopeHash(scan.head.envelope) == scan.head.revision.envelopeHash`.
- Rationale: the stored fingerprint is the committed identity; re-encoding proves the content in memory is that version.
- Alternative: compare scoreHash only; rejected (envelope covers locks, constraints and plan too).

## R3 Planted cases
- Decision: (a) a scan copy whose head is the second version's snapshot (`snapshotAt`); (b) a scan copy whose head envelope has one note moved. Both give match = false with the right failed check; a report copy with `matches = true` forced fails `checkRecoveryReport`.

## R4 Text time
- Decision: UTC ISO-8601 with milliseconds from `createdAt.ms`.
