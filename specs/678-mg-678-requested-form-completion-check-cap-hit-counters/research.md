# Research: MG-678

- Decision: call class = MG-833 request role label. Rationale: the label every request already carries for the
  workspace ledger and audit; no new field. Alternative: audit provider class - classifies providers, not calls.
- Decision: share = ceil(remaining / roles) per limited dimension, as the coordinator's fairCallShare for calls.
  Alternative: fixed fraction - needs a new setting.
- Decision: the form check wraps the MG-668 instrument score rules. Alternative: new comparisons - second rule set.
- Decision: retry regression only (ledger scope). The rule lives in ai::isAutoResendable and ws::classifyFailure.
