# Contract: C20 node (worker → lead)

On "implemented" (blocked on RP-157 or awaiting check), all of the following hold:

1. `docs/lab/paper/argument-nodes/C20.md` exists with the six fields in parent order and a Check line; `argument-map.md`
   is unchanged.
2. The six fields total at most 275 words (heading and Check line excluded).
3. The final wording limits reproducibility to the deterministic offline path and does not call LLM-dependent outputs
   reproducible.
4. Every factual sentence has a row in `trace.md` pointing to a counted matrix link, a `counterarguments.md` C20 entry,
   a red-team finding, or an X result or deviation; merged-but-unreviewed links are marked provisional and never sole
   support.
5. Experiments: X1 results with scope (one machine, fixed build, no perturbation); deviations 8 and 9 conceded if X5-X7
   are cited.
6. Each edge has relation, justification and status; disagreements with existing nodes are flagged.
7. RP-157: every finding in `lit/redteam-C20.json` has an answer row; if the file is absent, the Check line says
   "awaiting RP-157" and the report says "implemented, blocked on RP-157".
