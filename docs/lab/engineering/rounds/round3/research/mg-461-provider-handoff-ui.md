# MG-461 Provider handoff UI: research notes

Round 3 research note. New source S823 and reused sources S310, S790 and S821 are registered in
docs/lab/engineering/research/sources.json and docs/lab/engineering/research/source-register.md. S823 was read on 2026-12-01 as a read-only page
fetch. Claims are paraphrased.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S823 | Nielsen (NN/g), Confirmation Dialogs Can Prevent User Errors (If Not Overused) | When to confirm; be specific; labels and defaults | Confirm only consequential actions, such as irreversible ones, ones that destroy work or ones that cost money. Be specific about what will happen. Avoid an affirmative default. Overuse trains people to click through. | Handing work to a provider can send song data elsewhere and cost money. The dialog first shows a specific preview: what moves, what stays and why, the exact context and the budget. Consent is asked only when Hand off is pressed for a provider target. Declining changes nothing. Offline needs no confirmation. | Ask for consent while browsing targets (rejected: early prompts get clicked through). Hand off without a preview (rejected: the decision would not be specific). | `test_provider_handoff_dialog` previewConsentApplyReopen. |
| S310 | Amershi et al. 2019 | G1/G2 (make clear what the system can do and how well) | People should see what the AI will act on. | The preview shows the minimized MG-361 role context that the new provider would receive. It is saved song state, never an earlier conversation, so the person sees the actual payload basis. | Show only the provider name (rejected: hides what is shared). | `core.provider_handoff` preview schema check, which also confirms the song title is absent. |
| S790 | Atil et al. 2024, Non-Determinism of "Deterministic" LLM Settings | Abstract | Identical requests can yield different answers. | Done tasks keep their saved results and are never sent again. Tasks whose request outcome is unknown stay where they are until the person decides them. | Re-send unfinished-looking work automatically on the new provider (rejected: possible double charge and different answers). | `core.provider_handoff` done and unresolved tasks stay. |
| S821 | Rosala (NN/g), User Control and Freedom | Clear exits | People need clear, safe exits. | Close changes nothing. Offline is always offered as a target. | Provider targets only (rejected: offline continuation must stay available). | `test_provider_handoff_dialog` offline handoff without consent. |

Limitations: automated checks only. The provider profiles in the tests are opaque test ids and no real provider was
contacted. A real handoff followed by a real request belongs to the owner-pending MG-496 real smoke. The consent gate is
the host's MG-486 dialog; the tests replace it with a scripted function.
