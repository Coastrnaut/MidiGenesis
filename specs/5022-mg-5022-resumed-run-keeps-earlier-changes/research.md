# Research: MG-5022

Read in the code of this branch; no outside source is needed.

## R1 Where the earlier changes were lost

- **Finding**: the start of a resumed run emptied the list of kept changes and only remembered the drafts for reuse. The next save wrote the run's
  own changes and nothing else.
- **Decision**: put the earlier changes into the list of kept changes at the start.
- **Rationale**: listing, deciding, saving and reopening already work from that list.
- **Alternatives considered**: merging with the older record at each save (every save would have to know what was replaced); writing the
  older record back at the end (a program that stops in between would still lose them).

## R2 Is there another way to them today?

- **Finding**: the drafts stay in the song as branches "session/" and a number. The branch list, the history search and the comparison show the names.
  Nothing says which change they hold, and they can't be approved or rejected there. The approval inbox lists plans, milestones and
  stored candidates of sessions, not these branches.
- **Decision**: the change list has to keep them. The branch list stays as it is.

## R3 A cancelled run

- **Finding**: a cancelled run isn't offered for resuming, on purpose (MG-4749). So the changes can't come back by resuming.
- **Decision**: that rule stays; the changes are decidable without a run.

## R4 Which change replaces which

- **Decision**: by the short id.
- **Rationale**: the ids are given in the order of the roles, and a role is reached only after the recorded answers of the roles before it are read
  again.
- **Alternatives considered**: role and summary; two changes of one role can have the same summary.

## R5 When the run finishes

- **Decision**: drop what was not replaced.
- **Rationale**: every role was reached, so the run has given its complete result; older changes next to it would mislead. Their drafts stay in
  the song as branches.
