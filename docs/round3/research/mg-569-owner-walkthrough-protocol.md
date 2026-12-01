# MG-569 Owner walkthrough protocol: research notes

No new external source. Registered sources reused: S410..S413 (evaluation protocol sources: WCAG targets, Narrator,
Accessibility Insights, thinking aloud) and the AI Song Contest co-creation study cited in autocreator.md section 3
(creative control, alternatives, iterative audition and editing; explicitly "not proof this UI is usable").

| Decision | Basis | Alternatives | Test |
|---|---|---|---|
| One-page checklist linking the existing scripts instead of copying them | Each script already has its own checker (protocol, accessibility review, keyboard journey, owner scripts); copies drift | Fold everything into owner-validation.md (that guide is about hardware scripts) | `governance.owner_walkthrough` (references must exist) |
| Audition items refine W8: listen, mark weak places, one revision with candidate/current audition, optional DAW and MIDI device | AI Song Contest row: alternatives and iterative audition; controls that exist in both windows today | A/B panel (MG-500) not yet in the windows (found by MG-568) | `governance.owner_walkthrough` |
| Owner feedback only with date and source | Acceptance "owner feedback if provided"; MG-315 forbidden wording | Free-text summary by an agent (rejected: paraphrase and generalisation) | `governance.owner_walkthrough_negative` |

Limitations: an owner walkthrough is one expert user's observation (n = 1); time estimates are planning estimates, not
measurements; no participant study is required (OD-E1).
