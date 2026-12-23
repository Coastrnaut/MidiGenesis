# Data Model: MG-3926

- Input: the Claude Code program description (`helpRead`, `support.effort`, `support.effortLevels`) and the arm's
  `effort` string.
- Output: no error, or the error `factory.cli_effort_unavailable` with the message
  "the arm names effort E but Claude Code's <why>; nothing was sent", where <why> is one of
  "--help could not be read", "--help does not list --effort", "--help does not list that level".
- An empty effort is never refused for the effort; a needed isolation flag that cannot be confirmed still refuses with cli.flags_missing (MG-4116).
