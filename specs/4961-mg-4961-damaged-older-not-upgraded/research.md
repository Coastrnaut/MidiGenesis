# Research: MG-4961

## R1. Where the check is asked for
- **Decision**: in the shared open with the lock, which the commands, the studio commands and the tool server use.
- **Rationale**: a new writing command gets the check without doing anything.
- **Alternatives considered**: always, in the open of the file. Temporary copies would be checked twice, and a restore would name the wrong
  file.

## R1b. Which connection checks
- **Decision**: a read-only one, closed before the writing open.
- **Rationale**: the last writing connection that closes folds a journal left by a killed program into the song file, even when it wrote
  nothing. A read-only connection leaves both files as they are.
- **Alternatives considered**: only the writing connection, as first built. The refused command then changed the file it called unchanged.

## R2. The whole check or a part
- **Decision**: the whole one.
- **Rationale**: about 0.3 s for 20 MB and 10 s for 1 GB, once at the upgrade. The safety copy that follows reads the whole file as well.
- **Alternatives considered**: only the file's structure. It misses stored objects that lost their bytes.

## R3. The way out of a damaged song without a backup
- **Decision**: `export` reads an upgraded scratch copy.
- **Rationale**: until now a person got there by letting a command upgrade the damaged song itself. The dry run already makes such copies.
- **Alternatives considered**: reading the old tables directly. Each version's reading code would need each older format.

## R4. Measuring the cost
- **Decision**: `health` of an existing build on songs filled to 20, 200 and 1,000 MB.
- **Limitation**: that command checks a song of the current format; the check of the dates and links in an older one is not in the number,
  and other builds ran on the machine.
