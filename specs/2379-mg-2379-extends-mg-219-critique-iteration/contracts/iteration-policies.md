# Contract: MG-2379 iteration policies

```
std::string iterationFindingKey(const CriticFinding&);                      // metric|track|bar|bars
RoundDecision decideIterationRound(const RoundDecisionInput&);               // pure; FR-009 order
int iterationCollateralNotes(const Composition& before, const Composition& after, const std::string& track, int bar, int bars);
bool paretoNonDominated(const std::map<std::string,double>& chosen, const std::vector<std::map<std::string,double>>& all);
std::optional<int> minimalCandidateRound(const IterationResult&);
```

Reasons (exact prefixes): `rejected, rolled back: collateral N notes outside the finding > bound B`,
`rejected, rolled back: new finding <key> (severity S >= T)`, `rejected, rolled back: breaks prior obligation <key>
(resolved in round R)`. MG-219 reasons unchanged. Validation: `orch.iter.bad_request: maxCollateralNotes must be -1 or
0..10000`, `... newFindingSeverity must be -1 or 0..1`.
JSON when on: round `collateral`, `new_findings`, `pareto_non_dominated`, `pareto_compared`; result `obligations`.
