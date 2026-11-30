# Research: MG-283 Preference modeling

## Existing scope

- MG-093 `ListeningSession`: blind A/B trials with anonymized tokens, local choices, `resolvedPairs()`.
- MG-094 `PreferenceModel`: logistic utility over metric differences; unchanged.
- MG-274 ranking: Pareto fronts; it explicitly did not use Bradley-Terry because no human comparisons exist.

## Decisions

- **Model**: Bradley-Terry (S039, Bradley & Terry 1952): P(i preferred over j) = sigma(theta_i - theta_j). Ties count half a win each way (a common convention; Davidson-style tie parameters are out of scope).
- **Regularization**: L2 penalty lambda/2 * sum theta^2 (default lambda 0.1) gives a strictly concave objective, a unique finite optimum under perfect separation, and centred strengths (the gradient forces sum theta = 0). Alternative: MM algorithm with a reference item — rejected because it diverges under separation without a prior.
- **Solver**: Newton steps with the full penalized information matrix (Gaussian elimination); item cap 300 keeps it fast. Standard errors from the diagonal of the inverse; ranges are approximate.
- **Sufficiency**: explicit "none"/"insufficient"/"sufficient" with reasons, plus a data label stating whether any user data exist. With no human data this feature reports insufficiency and never claims a learned human preference.
- **No upload**: the module is in Qt-free, network-free mg_core; export is a local file with `"upload": "never"`.

## Sources (register)

- S039 Bradley & Terry (1952), bibliographic record — model statement (already informs MG-283).
- S036 (evaluation of musical metacreation systems; informs MG-283) — context that preferences are subjective and need real raters.
No new sources.
