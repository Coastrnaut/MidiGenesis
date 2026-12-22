# Research: MG-2355

- Decision: "role" = who controls what the recipient keeps (guide table column "Who controls it").
  Rationale: the parent MG-178 is about the local provider; the guide already defines that role per recipient; it is
  the one fact the in-app notice lacks. Alternatives: the MidiGenesis studio role using the provider (rejected: not a
  privacy-notice fact; provider-per-role is shown on the role settings).
- Decision: a new statement id `retention_control` after `retention`, not a change to the retention sentence.
  Rationale: keeps every existing statement byte-identical (FR-004) and lets the test find it by id.
- Decision: `controlledBy` on `RetentionDisclosure`. Rationale: one owner of per-recipient wording; the payload preview
  serialises named fields only, so its output is unchanged.
