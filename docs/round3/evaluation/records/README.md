# Evaluation records (MG-315)

One Markdown file per performed (or deliberately skipped) walkthrough, named `W<n>-<YYYY-MM-DD>.md`, filled from the
record form in [protocol.md](../protocol.md#record-form). No records exist yet: every walkthrough is pending.

Rules enforced by `python -I scripts/evaluation_protocol_check.py`:

- `performed` needs Date (YYYY-MM-DD), Source revision (commit hash) and Performer role (`owner` or `P<n>`).
- `not performed (reason)` needs the reason in parentheses.
- `owner-walkthrough` records have Performer role `owner`; `P<n>` or `participant-session` records need Consent
  record `C<n>`.
- No names, e-mail addresses or user-profile paths; the forbidden wording of the protocol applies without exemption.
