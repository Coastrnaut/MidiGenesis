# Research: A script run says what stays

## Which lines changed the song

- **Decision**: compare all branches' newest versions before and after each line.
- **Rationale**: a script may contain any command; the version is the one mark that all edits share. It also finds a line that changed something and was then refused.
- **Alternatives considered**: a list of changing commands (gets old); only the target branch (lines may name others); counting successful lines (reading lines would count).

## Can an existing file be replaced

- **Decision**: Windows: it isn't read-only and can be opened for deleting with full sharing; short locks are tried again for the same time as the real replacement. Linux and macOS: it isn't a folder.
- **Rationale**: these are the conditions of the replacing rename itself. Opening for writing would refuse files that can be replaced.
- **Alternatives considered**: replacing the file with its own content (changes its time and could lose it); only comparing attributes (misses a file that is open elsewhere).

## Where the false sentence comes from

- **Decision**: remove it from the general `writeOutput` and let each command say what is true.
- **Rationale**: only the command knows what it stored. R283 found two commands that store in the song before they write: `run` and `song create` (MG-4834).
