# Quickstart: validate RP-127 (C10 node)

From `C:/GIT/MidiGenesis/docs/lab/paper`:

1. Fields and words by the RP-002 rule (six field lines, bold labels included; heading, bullet markers, Check line
   and notes outside the fields excluded; the lead's node_words.py gives the same count):
   `python -I -c "import re;t=open('argument-nodes/C10.md',encoding='utf-8').read();b=re.findall(r'^- (\*\*(?:Claim \(final\)|Warrant|Qualifiers|Strongest counterargument|Experiments|Edges):\*\*.*(?:\n  .*)*)',t,re.M);print(len(b),len(' '.join(b).split()))"`
   → `6 <= 275` (274 on 2026-12-03). Dated note 2026-12-03 (RP-127 T051): replaces the old check of the labels
   `**Final wording`/`**Counterargument` and the whole-file count (532); the node uses `Claim (final)` and
   `Strongest counterargument`.
2. Compare each cited work in the node with `claim-evidence-matrix.csv`. Each must be counted, or marked provisional.
3. Each X statement must match `experiments.md` (Setup: no network and no provider; logged command count) and
   `preregistration.json` (RQ10 arm deferred).
4. `git status --short docs/lab/paper/argument-map.md` should show no change from this feature.

## Results

Run 2026-12-03 (RP-127 implement), node `docs/lab/paper/argument-nodes/C10.md`:

- Fields: 6 of 6 present and non-empty (SC-001); six-field word count 275 (SC-003).
- Format: heading and field labels follow the sibling nodes (C06, C11, C12: `### C10 (RP-127) - ...`, "Claim (final)",
  "Strongest counterargument") so the lead can merge them uniformly; step 1's label list was checked with those labels.
  The `## C10` substring check passes.
- Trace: 0 untraced statements (SC-002); every cited work is counted in `claim-evidence-matrix.csv`; 0 provisional
  links in the six fields (the loopback and relay qualifiers from links merged in RP-074 and RP-076 are listed under
  Open items for use after re-review).
- Strongest counterargument: the register's accepted-provider objection (touches R1-R3), partly conceded, partly
  rebutted.
- Experiments: states that no X measures disclosure (SC-004), names the deferred RQ10 arm, cites X1-X7 offline
  completion as feasibility only.
- Edges (SC-005): qualifies C04-C06 (confirmed by the map); depends on C11 (flagged; C11's node states C11 depends on
  C10, so the lead should decide whether the pair is mutual or one direction); qualifies C12 (flagged; "related to" not
  needed, since consistent with C12's node, which states C12 depends on C10); qualifies C09 (reciprocated 2026-12-03: C09 lists "qualified by C10"). No circular
  justification: each edge carries its own reason.
- argument-map.md unchanged by this feature (step 4).
- Status: implemented, awaiting the lead's adversarial check.

## Results (round-3 review fixes, 2026-12-03)

- Warrant ends "Request, payload and destination bound what leaves the machine; retention bounds what is kept on
  it."; R3 now reads default-deny tool-time controls; R4 adds that retained stores can be extracted (ACL 2025).
- Qualifiers: stale Progent analogy dropped (Silent Egress gives one small direct ablation); loopback-binding
  (POMACS; Ollama in the Wild) and no-relay/redirect (EchoLeak) promoted from Open items; PAPILLON cited for the
  redaction cost, local-model weakness from LLM-Redactor.
- Edges: "depends on C11" replaced by "qualifies C11" (no cycle with C11 depends on C10).
- Open items list the round-3 statuses (Rescriber, CHI walkthrough and Wang under R4 not counted; Silent Egress one
  ablation; shared AgentDojo/CaMeL authorship) and the counterargument note left out for length.
- Six fields: 275 words; trace table updated (untraced 0). T017 (heading form) stays open for the lead.

## Results (red team RP-147, 2026-12-03)

- Claim (final) and `revised_claim` (lit/C10.json, wording_log entry) take the red team's proposed wording: fewer
  content categories, effect on MidiGenesis traffic unmeasured (RQ10 deferred), minimization does not bound
  inference, no guarantee, provider retention after consent; the non-provider clause is kept.
- Counterargument field states the red team's strongest counterargument (declared boundaries are not measured
  disclosure) and concedes it; rebuttal limited to the offline path and the off-by-default transcript setting. The
  claim-level `counterargument` in lit/C10.json records the same.
- Warrant: R1 limited to the offline generation path, PAPILLON marked hybrid; R2 to payload excess (LLM-judged);
  R4 to chatbot transcripts. Qualifiers add unmeasured whole-application egress (Kollnig, pending re-review) and
  inference from what is sent (Staab); LLM-Redactor and the PAPILLON redaction cost moved to the reason notes.
- Open items list all red-team merges pending re-review and the qualifiers to add once counted.
- Six fields: 272 words; trace table updated (untraced 0). T017 (heading form) stays open for the lead.

## Results (round 4, review-round4-C10.json, 2026-12-03)

- Warrant R1 no longer cites PAPILLON for "sends nothing": no provider request by construction (Kleppmann et al.;
  Spiekermann and Cranor); hybrid pipelines leak less when work stays local (PAPILLON; LLM-Redactor, 43.6% vs 94%).
  Warrant R3 names Silent Egress as the only destination-allowlist test.
- Counterargument response: "no traffic capture; in-process counters (MG-292) cover startup, idle and declined consent
  only" (node and claim-level counterargument in lit/C10.json).
- revised_claim sentence 2 per claim_wording ("has not been captured by traffic capture"; in-process tests named),
  wording_log entry; node Claim (final) matches.
- Qualifiers: pending markers removed for the reviewed round-3 merges; Ganesh/Xin (45-74%), Weichselbaum (14 of 15
  hosts; 75.81%) folded in; Brandimarte (control paradox) added as pending re-review; 94.68% removed from open items.
- Edge to C04-C06 downgraded to flagged (C04.md, C05.md, C06.md do not reciprocate; argument-map P5 only).
- Claim-level redteam_response CL-01 (b), CL-02 (c), CL-03 (b) added.
- Six fields: about 271 words (16-word warrant sentence cut). T017 (heading form) stays open for the lead.
- Round 5 (review-round5-C10.json): one MG-292 list (startup, short idle, settings edits, declined consent) in
  revised_claim, counterargument, CL-02 and node; gaps and node name the track-name tool-result path (reported to
  engineering); C12 edge reciprocated; six fields 275 words by wc -w including bold labels (266 without). T017 stays open.
