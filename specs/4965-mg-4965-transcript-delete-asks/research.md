# Research: MG-4965

## R1 Which question box

- Decision: the studio's existing one (`confirmDelete_`, provider_studio.cpp:105).
- Rationale: its preset is No, Escape and the close button mean No, and MG-4864's list already has its row (`gui/provider_studio.cpp`, "Delete transcripts").
- Alternatives considered: a box with named buttons ("Delete", "Keep"): clearer words, but a second kind of box for the same act in the same place.

## R2 Where the numbers come from

- Decision: `TranscriptStore::planExpiry`; with a retention of 0 for "all" (every entry counts), with the stored retention and no hold for "kept".
- Rationale: it reads with the same rule as the deletion: a file whose name the studio doesn't write, or that is no transcript, counts as foreign in both. It writes nothing.
- Alternatives considered: the note's number of kept entries: it is older than the press and leaves out what has expired since.

## R3 A change while the question is open

- Decision: build the question again after a Yes and compare its text; a difference asks again.
- Rationale: a reply can arrive while the box is open and write a transcript. The text holds every number and date shown, so equal text means the person agreed to what is there now.
- Alternatives considered: locking the folder while the box is open: the reply's transcript would be lost.
- Limit: a change that leaves all numbers and dates the same (one file replaced by an equal one, by hand) is not seen.

## R4 The hourly check

- Decision: `asking_` is set while the box is open, as for the two other questions. `expireTranscripts` then does nothing.
