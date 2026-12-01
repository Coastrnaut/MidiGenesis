# Research: MG-567 Archive portability test

Sources: S925 (SQLite: Single File Database, new), S081 (DPAPI CryptProtectData, reused). Notes in
docs/round3/research/mg-567-archive-portability-test.md.

## R1 Why the database snapshot is portable
- Decision: rely on the archive's single SQLite snapshot plus manifest; verify application-level independence (paths,
  keys, ciphertext) explicitly.
- Rationale (S925): the database file format is cross-platform (word size and byte order), so a copied file opens on
  another machine; the remaining risks are application data that binds to the source machine.

## R2 DPAPI dependency
- Decision: protect a transcript with the real DPAPI cipher in the source and require that the archive carries none of
  it and the imported song opens with no key.
- Rationale (S081): DPAPI current-user ciphertext normally decrypts only for the same user on the same computer, so any
  song content depending on it would not be portable.

## R3 Other-machine stand-in
- Decision: separate process with a different user-profile environment and working directory, renamed archive, new
  folder with spaces and non-ASCII characters.
- Alternatives: a second Windows account or VM (not available to automation; owner-only).
