# Research: MG-1724

- Decision: extend `album create`, not a new command. Rationale: the album bible is created there; one command for
  both is the AC; a new verb would duplicate the store checks. Alternative: `album plan` (another catalogue row, more
  docs).
- Decision: string-typed `--tracks` with a digit pattern. Rationale: matches how other numeric CLI options (compile
  seed) are declared; the handler checks the range.
- Decision: arc slots opener/up/down/closer and energies by slot. Rationale: the album order profiles read slots and
  energies; planned values give `album order` something to work with before the music exists.
- Decision: print `track_list` only with the options. Rationale: keeps current outputs byte-stable for existing users.
