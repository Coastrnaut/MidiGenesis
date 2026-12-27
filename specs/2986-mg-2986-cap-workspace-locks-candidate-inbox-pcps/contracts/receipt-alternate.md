# Contract: provider alternate on a landing (MG-2986)

```cpp
struct ReceiptAlternate { RevisionEnvelope proposed; std::string provenance = "{}"; };
struct ReceiptInput { /* existing fields */ bool nativeFallback = false; std::optional<ReceiptAlternate> alternate; };
struct Receipt { /* existing fields */ std::optional<CandidateId> alternateCandidate; std::optional<ProposalId> alternateProposal; };
Result<Receipt> RequestJournal::recordReceipt(const ReceiptInput& in);  // ws.journal.invalid for the new refusals
```

`RequestJournal::proposal(id)` opens either proposal of the pair (decoded version and candidate with its provenance).
