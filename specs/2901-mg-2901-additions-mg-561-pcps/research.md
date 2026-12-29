# Research: MG-2901

## Decision: work the state out when reading
- **Decision**: The version names its draft (MG-4147, MG-2887) or its candidate (promotion). The missing second write is worked out from it.
- **Rationale**: It holds for a stop at any moment, and it corrects songs that were stopped before this feature.
- **Alternatives considered**: One transaction for version and session state. The state is a checkpoint blob of the window, the version is made in the document layer; it would couple both and leave older songs wrong.

## Decision: the draft's name decides
- **Decision**: Notes are never compared.
- **Rationale**: A later edit or an undo makes the notes differ although the change was approved.
- **Alternatives considered**: Compare the music of the head with the draft; wrong after the first edit.

## Decision: what counts as taken
- **Decision**: An approval with a named draft; a promotion (a merge with a promote decision and the candidate as second parent); a limited promotion, which its scope text names ("partial-merge <version> ...; promotion of ...").
- **Rationale**: These are the ways in which the window and the command line store the acceptance today.
- **Alternatives considered**: Any merge of the draft's branch. MG-2011 decided that an ordinary merge is no promotion.

## Decision: a part taken in Candidate decisions
- **Decision**: The composer session shows it as applied (the version names the draft). `studio proposals` keeps it as staged, as today, because accepting some bars there writes no accepted record.
- **Rationale**: Each place then says after a stop what it says without one.

## Decision: unknown
- **Decision**: An approval without a named draft on the version that a proposal was made on makes that proposal's state "unknown".
- **Rationale**: The approval could be this proposal or another one. The next approval on a newer version says nothing about it.
