# Research: MG-4104

- Decision: refuse only a stored Offline. Rationale: choosing Claude Code stores no network mode and the default loads as Offline;
  refusing the default would cut off every current Claude Code user (binding rule: a missing stored field takes the old route).
  Alternative: refuse the default too; left to the owner.
- Decision: read the mode at every send start from the settings file. Rationale: covers restarts and other windows; cheap.
- Decision: prepare and Send both check. Rationale: prepare keeps the refusal before the preview; Send covers a preview opened
  before Offline was chosen. Each call is one line beside the existing guards; the usage-reader code is untouched.
- Decision: the factory resolvers check before building a factory route. Rationale: factory sends do not go through prepare.
