# Contract: s5a findings check and facts text

Core: `mg::orch::S5aFindingsCheck mg::orch::checkS5aFindings(const Json& reply, const std::vector<CriticFact>& sent)`.

A finding is accepted when all hold:
- location: integer `bar` >= 1, or non-empty string `note`, or "bar"/"bars" + optional spaces + integer >= 1 in `problem` or `change`;
- facts: `facts` is a non-empty array of strings, every one an id of `sent`;
- uncertainty: non-empty string `uncertainty`, or number `confidence` in [0, 1].

`studio critique s5a` result, added keys: `facts_text` (string, criticFactsText of the facts, in the dry run, success, provider-failure and not-JSON results),
`accepted_findings` (integer) and `rejected_findings` ([{index, reasons: [string]}]) when the reply is one JSON object. An object without a `findings`
array gives 0 and [] and no warning.

When some findings are rejected, one warning names their count.
