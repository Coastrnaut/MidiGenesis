# Data model: MG-287

- **Correlation** `{n, excluded, defined, rho, tauB, rhoCi[2], tauCi[2], pPermutation, note}`.
- **MetricTable** `map<"arm|prompt|seed", map<metric, optional<double>>>`.
- **HumanValidity** `{provenance, humanEvidence, label, rows[{metric, scale, Correlation, holmAdjustedP}],
  reliability[{scale, level, units, raters, pairable, alpha?}]}`.
- **InvarianceRow** `{metric, perturbation, expectation (invariant|near-invariant), maxAbsChange, pieces, pass}`.
- **KnownGroupsRow** `{metric, expectation (lower|unchanged), n, shareExpected, maxAbsChange, test, r, ci, verdict
  pass|fail|inconclusive}`.
- **GamingRow** `{metric, pieces, budget, meanTargetGain, meanOtherChange, flag gameable|inflatable|resistant}`.
- **RankStabilityRow** `{outcome, arms, cases, fullRanking, meanSeedTau?, bootstrapAgreement?, status}`.
- **ValidityReport** JSON `midigenesis.metric-validity` v1: studied metrics, human sections (status), checks, failures,
  limitations.
