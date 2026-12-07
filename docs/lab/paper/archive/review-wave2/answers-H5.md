# RP-180 answers, H5 (C10, C11)

| Objection | Claim/reason | Answer | Fields changed | New links (work_key, reason) | Contrary entries | Note |
|---|---|---|---|---|---|---|
| pl-09 | C11-R2 | b | C11-R2.revised_text; C11.revised_claim; C11.gaps; C11-R2.redteam_response | - | - | Verifier code check holds (src/ai/model_parameters.cpp:242-246 at f30c9b8d): unreported structured-output and tool-use support defaults to supported for non-Claude providers and is turned off only after a server rejection. The referee's further point (the MGL plan request sends no output schema) was not code-checked by the verifier and is not stated. |
| rse-07 | C11 (claim), C11-R2 | c | C11.revised_claim; C11.gaps; C11-R1.links; C11-R1.argument_note; C11-R2.revised_text; C11-R2.contrary; C11.redteam_response (CL-RP180-rse-07) | arxiv:2601.06118 (Fu et al., IEEE TC 2026), C11-R1, indirect, verifier supports | arxiv:2510.25506 (Angermeir et al., ICSE 2026), C11-R2, context (verifier partial, indirect) | Verifier code check holds: wire logs have no temperature, top_p or top_k; real-run-meta.json has no GGUF checksum and no LM Studio or llama.cpp version; the Claude effort setting is recorded, which the text now says. Fu's range worded as the verifier corrected it (significant for probabilities 0.1-0.9, small near 0 or 1). Answer recorded once, at claim level. |
| rse-11 | C10 | b (record only) | C10.redteam_response (RP180-rse-11) | - | - | Already answered: C10 revised_claim says no traffic capture and names the in-process test scope. Labelling the manifest field as declared goes to the lead. |
| law-06 | C10 (claim), C10-R2 | b | C10.revised_claim; C10.redteam_response (RP180-law-06) | - | - | Claim now says consent records the agreement to send, not that the person holds the rights to send the material (imported or third-party tracks included). Recorded at claim level only; C10-R2 text unchanged. |
| rse-03 | C20-R4 (group H5 in objections.md) | not applied | none | - | - | Target is C20, an H6 claim; this agent writes only C10/C11. See below. |
| rse-04 | C20-R1 (group H5 in objections.md) | not applied | none | - | - | Target is C20, an H6 claim; this agent writes only C10/C11. See below. |

Rejected candidates: none for C10/C11. The round-16 verifier files hold three entries bearing on this group (rse: Fu
et al. supports on C11-R1; Angermeir et al. partial on C11-R2; Siddiq et al. arxiv:2512.00651 supports on C20-R4, not
this group's claim, so not added here). The pl and law verifiers proposed no works for C10 or C11.

## Not applied as decided (with reason)
- rse-03 and rse-04 are assigned to group H5 in `review2/objections.md`, but their decisions target C20-R4, C20-R1
  and the reproducibility statement. C20 belongs to H6 and this agent may write only `lit/C10.json` and
  `lit/C11.json`. The lead should route both to the H6 agent or apply them directly: rse-03 concede the artifact gaps
  (no persistent identifier, run outputs in a gitignored folder, X8 outside the manifest with absolute paths, X4
  command pending, compiler without version, no manifest generator) as pre-submission tasks; rse-04 concede that the
  20 fixture hashes are of LF blobs and fail on a default Windows CRLF checkout (0 of 20; 20 of 20 after LF
  normalisation), with the .gitattributes chore sent to engineering. If C20 was already answered for these two by
  H6, no further action.
- rse-07: the decision targets C11 and C11-R2; the answer is recorded once, in the claim-level `redteam_response`,
  with the R2 text change listed in its action field.

## Manuscript items for the lead (claim text the manuscript repeats, if any; line and fix)
1. `manuscript.md:1414-1417` (pl-09). Now: capability checks use declared capabilities and per-model parameters. Add
   after the source list: "For other providers, structured-output and tool-use support that the provider does not
   report is assumed and is turned off only when the server rejects a request (`src/ai/model_parameters.cpp:242-246`)."
2. `manuscript.md:513-515` (sec 5.8 Inputs) and `manuscript.md:2138` (Appendix H RQ11) (rse-07). Add to 5.8: "The
   MG-286 records hold model and served names, token limits, usage and the Claude effort setting, but no sampling
   parameters, no checksum of the local weights file and no LM Studio or llama.cpp version." Add to the RQ11 row:
   "each call records sampling parameters, weights checksum and runtime version." Engineering task: add these fields
   to the dispatch record.
3. `manuscript.md:1096-1098` (law-06). After "which consent does not cover.", add: "Consent records the person's
   agreement to send, not that they hold the rights to send the material, imported or third-party tracks included."
4. `artifact-manifest.json` "network" field (rse-11): label it "declared from code inspection; no egress capture".
   Same for X8's `provider_calls: 0`.
5. rse-03 and rse-04 (C20): see "Not applied" above.

## Grade proposal after answers (A-D rubric in peer-review/claim-strength.md)
- C10: C (unchanged). Design rationale with no traffic capture. law-06 narrows the consent wording. No links change
  (3/6, 2/6, 6/8, 2/4).
- C11: C (unchanged). Design rationale, and the benefit is not evaluated. rse-07 is answered by concession, so the
  grade does not fall to D. Fu et al. adds one indirect counted link to C11-R1 (about 2/6 direct/counted). R2 to R4
  are unchanged.
