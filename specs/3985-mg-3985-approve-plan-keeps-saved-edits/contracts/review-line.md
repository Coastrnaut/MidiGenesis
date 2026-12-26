# Contract: the line before approval and the stopped approval

- Label `aiSongReviewLine` on the Compose with AI page, visible only in the review step, plain text, also the accessible text.
- The texts are those of FR-008, FR-009 and FR-010 in [spec.md](../spec.md), word for word.
- A stopped approval sets the status of FR-011, returns "not approved", stays in the review step, writes no record and
  calls no provider.
- `Approve plan and generate` stays enabled, so that the status can say why.
