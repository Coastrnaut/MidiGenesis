# Contract: apply answer (MG-3012)

```cpp
namespace mg::edit { Status CandidateStore::check(const std::string& id, const Composition& current, const std::string& currentToken) const; }
namespace mg::orch {
struct ApplyAnswer { bool applicable = false; std::string code; std::string reason; };
Result<ApplyAnswer> CandidateFlow::applyCheck(const std::string& id, const ws::Actor& actor);  // error only for store I/O
}
```
Codes: candidate.person_only, candidate.unknown, candidate.legacy, candidate.orphan, chart patch recheck codes,
candidate.altered, candidate.applied, candidate.reserved, candidate.sibling_approved, candidate.stale.
