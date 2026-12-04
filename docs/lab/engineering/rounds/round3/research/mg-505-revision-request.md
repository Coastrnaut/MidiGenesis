# MG-505 Revision request: research notes

Round 3 research note. One new source (S893) and registered sources (S327, S814, S438, S791) inform MG-505; all are
recorded in docs/lab/engineering/research/sources.json and docs/lab/engineering/research/source-register.md.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S893 | Wu, Terry & Cai, AI Chains (CHI 2022) | Abstract | Steps whose intermediate data people can inspect and edit made LLM work more transparent and controllable. | The exact payload is shown before sending and a send is refused when it no longer matches the saved request. | Hidden prompt with the whole song (rejected). | `core.revision_request` payload checks; `test_revision_request_panel` preview |
| S327 | Louie et al., Novice-AI Music Co-Creation via AI-Steering Tools (CHI 2020) | Abstract | Restricting generation to parts of the music and offering alternatives raised control and trust. | Requests target a region (bars, tracks) and produce a new alternative, never an overwrite. | Whole-song regeneration (rejected). | child of the same task and base |
| S814 | W3C, PROV-DM | 5.2.2 Revision | A revision is a new entity derived from an original. | The result is a child candidate with a lineage link; the parent never changes. | Update in place (rejected). | parent byte-identical, lineage chain |
| S438 | UK GDPR principle (c), data minimisation | Principle (c) | Process only what is necessary. | Only the region's notes are sent; personal notes and reasons only when ticked. | Send everything (rejected). | payload holds no personal text unless included |
| S791 | Stripe API, idempotent requests | Retries | A request whose outcome is unknown may have been processed. | An uncertain send is never resent automatically; resending needs the person's acknowledgement. | Automatic retry (rejected). | uncertain after reopen, refused without acknowledgement |

Decisions without an external source:

- The request text is saved as an MG-456 correction request first, then one revision record; a crash between the two
  leaves a saved prompt without a revision record.
- Provider calls are made only by the host's provider path (consent gate, guarded transport, budget, audit); this
  module records the send intent before and the validated outcome after.

Limitations:

- No real provider revision was produced; replies are scripted mocks labelled mock.
- A crash between storing the child and recording the outcome leaves the request uncertain while the child exists.
