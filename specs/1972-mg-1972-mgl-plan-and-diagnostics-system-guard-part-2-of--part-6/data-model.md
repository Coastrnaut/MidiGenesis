# Data model: MG-1972

RegisterFit { engine, role, low, high, feasible, minimumSpan?, fit? (engine id) }.
Rule: fit is set only when feasible == false and a candidate's probe is feasible; candidates exclude `engine`.
