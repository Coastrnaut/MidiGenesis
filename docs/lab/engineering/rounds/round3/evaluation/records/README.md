# Evaluation records (MG-315)

One Markdown file per performed (or deliberately skipped) walkthrough, named `W<n>-<YYYY-MM-DD>.md`, filled from the
record form in [protocol.md](../protocol.md#record-form). No records exist yet: every walkthrough is pending.
MG-540 Narrator and high-contrast runs use `NR<n>-<YYYY-MM-DD>.md` and `HC<n>-<YYYY-MM-DD>.md` with the record form in
[accessibility-review.md](../accessibility-review.md#record-form) and are also checked by
`python -I scripts/accessibility_review_check.py`.
MG-568 keyboard-only passes use `KB1-<YYYY-MM-DD>.md` with the record form in
[keyboard-journey.md](../keyboard-journey.md#owner-record-form), checked by `python -I scripts/keyboard_journey_check.py`.

Rules enforced by `python -I scripts/evaluation_protocol_check.py`:

- `performed` needs Date (YYYY-MM-DD), Source revision (commit hash) and Performer role (`owner` or `P<n>`).
- `not performed (reason)` needs the reason in parentheses.
- `owner-walkthrough` records have Performer role `owner`; `P<n>` or `participant-session` records need Consent
  record `C<n>`.
- No names, e-mail addresses or user-profile paths; the forbidden wording of the protocol applies without exemption.
MG-569 checklist items use `AU<n>-`, `US<n>-`, `AC<n>-` or `HW<n>-<YYYY-MM-DD>.md` with the record form in
[owner-walkthrough.md](../owner-walkthrough.md#record-form), checked by `python -I scripts/owner_walkthrough_check.py`.
