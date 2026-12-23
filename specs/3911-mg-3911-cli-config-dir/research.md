# Research: MG-3911

- Decision: pass the variable through the one shared environment list. Rationale: sends and usage reads both use it, so
  the usage guard always watches the login that is used. Alternatives considered: a factory option `--config-dir` (a second
  way to say the same thing; the lead asked for the variable).
- Decision: record at consent. Rationale: the plan hash stays the same and consent is the act that ties a person to an
  account. Alternatives considered: in `run.json` (changes every plan hash when set, and a plan is not account-bound).
- Decision: compare tidied text (`.` and `..` resolved, one kind of slash, no slash at the end), upper and lower case
  counted. Rationale: no access to the folder; a false refusal is cheap. Alternatives considered: asking the file system
  (touches the folder).
- Decision: an empty value counts as not set and is not passed. Rationale: an empty value names no folder.
- Decision: a relative path is refused. Rationale: Claude Code is started in a temporary folder, where a relative path
  would name another place.
- Decision: a run without the variable against a consent that names a folder is refused, and the reverse too. Rationale:
  the lead's rule; both are a change of login.
