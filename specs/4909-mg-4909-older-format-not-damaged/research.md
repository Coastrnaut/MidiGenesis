# Research: MG-4909

## R1. How an older file is recognised
- **Decision**: the reading open's own refusal `ws.store.read_only` starts a second open for an integrity check only; it counts as
  older when the file's format number lies between 1 and the one before this program's.
- **Rationale**: the open already reads that number before anything else; MG-4049 built the second open so that it neither
  upgrades nor writes.
- **Alternatives considered**: reading the number from the file header (a second reader of the same fact); upgrading a copy in a
  temporary folder and checking that in full. The copy would also cover the history, but costs the song's full size on the disk
  and a whole upgrade for each check.

## R2. What can be checked without the upgrade
- **Decision**: pages, links between records, stored objects by fingerprint, exactly one song record, recorded steps equal to the
  program's own steps up to the file's format.
- **Rationale**: these need no table that a later format adds. The upgrade itself refuses altered steps, so "it is upgraded when
  you next open it" would be false without the last check.
- **Alternatives considered**: the history and the record checks; they read columns that older formats lack. The answer names this
  limit.

## R3. Exit code
- **Decision**: 0. See the spec's first clarification.
- **Alternatives considered**: a new code of its own: every script and guide that treats other codes than 0 as a failure would keep
  the false alarm, and the exit codes are one shared table of all programs.

## R4. Which formats exist
- **Decision**: the tests run over every format from 1 to the one before the program's, so a new format is covered by itself.
  R291 ran on a program with format 11; the format is 12 at c4f3744e99.
