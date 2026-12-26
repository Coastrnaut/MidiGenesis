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
- **Decision**: pages, links between records, stored objects by fingerprint, each date and data check whose column the file has,
  exactly one song record, recorded steps equal to the program's own steps up to the file's format. All in one read transaction.
- **Rationale**: these need no table that a later format adds. Altered steps are damage: the upgrade refuses them (MG-4947).
- **Alternatives considered**: the history and the exchange log; reading them needs the current format. The answer names this limit.

## R3. Exit code
- **Decision**: 0. See the spec's first clarification.
- **Alternatives considered**: a new code of its own: every script and guide that treats other codes than 0 as a failure would keep
  the false alarm, and the exit codes are one shared table of all programs.

## R3a. A folder where no file can be made
- **Decision**: the retry of a reading open without journal helper files (MG-2784) returns its own answer when that is an older or a
  newer format; the first fault is returned otherwise, as before.
- **Rationale**: the retry has read the file; the first fault says only that the helper files could not be made.

## R4. Which formats exist
- **Decision**: the tests run over every format from 1 to the one before the program's, so a new format is covered by itself.
  R291 ran on a program with format 11; the format is 12 at c4f3744e99.
