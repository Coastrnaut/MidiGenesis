# Research: The replay report compares the source commit

## Where the recorded commit comes from

- **Decision**: `revisionMetadata(version).build.sourceCommit`.
- **Rationale**: MG-2609 stores the nine toolchain values in the commit record of every version, with a check value; the
  function already refuses damaged data. The version record itself holds four values only.
- **Alternatives considered**: a new column in the version record: needs a new storage format and gives nothing more.

## Whether recorded evidence changes

- **Decision**: No recorded file is touched. The new entries appear for a stored song, and for a plan file only when a recording
  is given and an event differs. `build` and `recorded_build` keep their four values.
- **Rationale**: The captures under tests/evidence are files with their own hashes; no test renders them again from this command.
  The captured reports are of plan files, and that output stays byte for byte.
- **Alternatives considered**: adding the commit to `build`: it would change every report of a plan file.

## The dirty mark

- **Decision**: equal commits with `-dirty` on either side are unknown.
- **Rationale**: the mark says that the source had changes that the commit does not hold. The history replay (MG-2609) says the
  same in its list of what is not established.
- **Consequence**: checks that expect "same" from a developer's own build hold only for a clean build. They read the expected
  answer from the running build's commit instead of assuming it.

## Bar and beat

- **Decision**: read the recording with the existing importer and use its time map; the event's tick gives bar and beat. When the
  recording cannot be read as a song, the replay's time map is used.
- **Alternatives considered**: a second reader of time signatures: a copy of existing code.

## The upgrade

- **Decision**: words only, in the refusal of the studio host's read-only open.
- **Rationale**: that open never upgrades. `midigenesis_ws backup` opens the folder for writing, which makes a safety copy and
  upgrades it; on a copy the original keeps its bytes. The store's own message stays, because the window shows it too.
