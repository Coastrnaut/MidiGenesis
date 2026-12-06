# Research notes: MG-313 Error and trust language

Sources: S380, S327, S310, S396, S397, S398 (docs/lab/engineering/research/sources.json). Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S396 NN/g error-message guidelines | Errors near their source, redundant non-colour cues, severity-matched presentation, plain specific language, constructive next steps, no blame, preserve input | Four-part messages with 1-3 verb actions; no blame words | Generic "An error occurred" | Checker: parts, actions, blame |
| S397 Microsoft error-message guidelines | Say what happened, why, and give a solution the user can perform; prevent or auto-correct where possible; background problems belong in status areas | Banners for background/task problems, dialogs only when blocking | Modal dialogs for every failure | Severity field per message |
| S398 NN/g visibility of system status | Knowing system state enables action; silent state changes erode trust | Distinct save, network, task and cost labels always visible | Single "error" state | Label coverage check |
| S310 Amershi et al. 2019 | Guidelines for making clear what an AI system did and supporting correction | Uncertain dispatch labelled; retry and discard always explicit; no automatic resend | Optimistic retry | Resend and done-claim rules |
| S327 Louie et al. 2020 | Non-deterministic generative output frustrates users when it does not match intent | Results that fail checks are kept as candidates with a reason, not silently dropped or applied | Hide failed candidates | candidate-failed-checks message |
| S380 Nielsen heuristic 9 | Help users recognise, diagnose and recover from errors | Every message names the next step | Error codes | Parts check |

## Today's studio (source at de63700)

- Close: "Save changes before closing?" with Save, Discard, Cancel; no statement of what is safe.
- Start: "A recovery journal was found. Restore the last autosaved state?" yes/no; Studio 2.0 replaces this with the
  recovery browser and the recovery-after-crash message.
- Status bar: "Ready. Offline algorithmic engine; no network used."

## Limits

The claim checker is lexical; unusual wording could evade it, so copy is written only through the catalog fields
and reviewed. Wording was not tested with people.
