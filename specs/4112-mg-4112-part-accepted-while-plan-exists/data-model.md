# Data model: MG-4112

No new entity or field.

- **Plan key of a side** (used only for the conflict decision): "none" when the version has no plan; otherwise the content
  hash of its plan component. The attached or detached state is not part of it.
- **Plan conflict**: reported when the incoming key differs from both the base's and the current side's key. Its row keeps
  the values "<state>:<hash>" for display, the reason plan_not_merged, the sentence "Plans are never merged; the target
  keeps its plan." and the single answer keep_current.
- **Merged plan state**: decided by the studio edit's rule on the current side (envelopeWithScore): detached with a reason
  when the merged music differs, otherwise unchanged.
- **Proposal state**: staged -> accepted after a written acceptance (studio.proposal.accepted event), as today.

See research.md R4 for the case table.
