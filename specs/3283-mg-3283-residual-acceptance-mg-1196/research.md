# Research: MG-3283

## R1 Check on the host, not in the prompt
- Decision: check the reply after it is received; do not change kS5aSystem (frozen by research ruling 165, core.s5a_reference).
- Consequence: a reply that follows the frozen prompt exactly (facts, problem, change) has no bar and no uncertainty and is
  rejected; the result says so. Open point for research: a prompt version asking for bar and uncertainty.

## R2 Proof of the residual ACs
| AC | Proof |
|----|-------|
| AC-1 one loopback request, zero non-loopback connections | cli.studio_critique_s5a_loopback (loopback stand-in server: one POST; 127.0.0.2, 10.x and names refused before connecting; no redirect followed); core.studio_critique_s5a (zero calls for every refusal) |
| AC-1 facts text printed | new: facts_text in the s5a result, asserted equal to critique facts' text |
| AC-1 planted run rejected | existing: non-loopback endpoints refused with zero calls; new: a planted reply with an unknown fact is rejected |
| AC-2/AC-3 bar or note, fact, uncertainty; no unlocated advice | new: checkS5aFindings with planted findings (test_s5a_findings) and accepted_findings/rejected_findings in core.studio_critique_s5a |
| AC-4 the 13 tasks implemented | specs of MG-1196 (passed); assertions above fail when planted out |

## R3 A real model run
Not needed for acceptance and never run here (no real LM Studio or model; owner rule). Reported as an owner step.

## Reply without a findings array

- Decision: report accepted 0 and an empty rejected list, with no warning.
- Rationale: there is nothing to reject; the reply is still saved with its hash, and a reader sees zero accepted findings.
- Alternatives considered: refusing the reply (would change MG-1196's existing behaviour for such replies).
