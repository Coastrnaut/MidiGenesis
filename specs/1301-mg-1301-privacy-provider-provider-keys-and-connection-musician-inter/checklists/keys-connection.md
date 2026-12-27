# Keys and Connection Requirements Checklist: MG-1301

**Purpose**: Requirements-quality review of the key source rule, ledger location, local offers and routing persistence
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is built.

## Credential privacy

- [x] CHK001 Is it stated for every new output (listing, announcement, error, settings) that key text never appears? [Completeness, Spec §FR-007, §FR-010]
- [x] CHK002 Is it specified which secure-store targets the saved-key presence check reads, and that it reads presence only? [Clarity, Contract §CLI]
- [x] CHK003 Are test-time stores (in-memory store, test prefix, scratch ledger) required so that no real store is touched? [Coverage, Spec §FR-010]

## Key source rule

- [x] CHK004 Is "usable ring key" defined with every condition (active, not removed, not exhausted, secret stored)? [Clarity, Spec §FR-003, Data model]
- [x] CHK005 Is the order ring → saved key → none stated once and used consistently in US2, US4 and FR-007? [Consistency]
- [x] CHK006 Is the announcement wording of each source specified? [Clarity, Spec §Clarifications]
- [x] CHK007 Is the behaviour for a corrupt ring ledger specified as reported rather than skipped? [Edge Case, Spec §Edge Cases, §FR-005]

## No silent switch, no resend

- [x] CHK008 Is it stated that the source does not change between ring and saved key during a connection? [Completeness, Spec §FR-004]
- [x] CHK009 Is it stated that resolving, listing and choosing an offer send nothing, and that ring sends keep the MG-871 no-resend rule? [Coverage, Spec §FR-002, §FR-004]

## Old route

- [x] CHK010 Is the behaviour without a ring ledger, with a single loaded model and without a routing group each defined as the earlier behaviour? [Coverage, Spec §US1-4, §US2-4, §US5-3]
- [x] CHK011 Are the existing tests that must stay unchanged named? [Traceability, Plan §Testing]

## Local offers

- [x] CHK012 Are offered models defined (loaded chat only, server order, first default) and excluded kinds listed? [Clarity, Spec §FR-001]
- [x] CHK013 Is the refusal code and "settings unchanged" defined for a choice that is not offered? [Completeness, Spec §US1-3]
- [x] CHK014 Is the case of a list changing between offer and choice addressed? [Edge Case, Spec §Edge Cases]

## Ledger location

- [x] CHK015 Is the location rule given for each platform (Windows, macOS, Linux) with the base variable and fallback? [Completeness, Research §R3]
- [x] CHK016 Is the behaviour when the base environment variable is missing defined? [Edge Case, Data model]
- [x] CHK017 Is the Linux limitation (no secure ring store in the command line) stated with its effect on the listing? [Assumption, Spec §Assumptions]

## Routing persistence

- [x] CHK018 Is "saved" defined as written and read back equal, with a code for a failed save? [Measurability, Spec §FR-009]
- [x] CHK019 Is it stated that a refused or failed save leaves the stored table unchanged? [Completeness, Spec §FR-009]

## Test coverage and scope

- [x] CHK020 Does each acceptance item map to exactly one named test with its failure plant? [Traceability, Contract §Tests]
- [x] CHK021 Is the ledger name mismatch (MG-485 vs the routing table of MG-484) noted with the chosen reading? [Conflict, Spec §Input]
- [x] CHK022 Are the studio-window parts marked as GUI splits and kept out of this feature's scope? [Scope, Plan §Splits]
- [x] CHK023 Are mock transports and providers required to be labelled mock and never counted as real? [Coverage, Spec §Edge Cases]
