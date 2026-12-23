# Research: MG-3952

- Decision: one hand-written scanner for the new reading, called by both readers. Rationale: the pattern of the compiler and the scanner of
  the brief reader differed in range (0 to 99 over 2 to 16, against 1 to 32 over 1 to 32) and in borders. Alternative: correct both; they
  would drift apart again.
- Decision: a note value needs the upper number 1 or the word "note". Rationale: the common note values are 1/4, 1/8 and 1/16; "6/8 arp" and
  "12/8 bass line" name metres. Alternative of the ledger row: any fraction before a note word; it loses those metres.
- Decision: the mark value 3 instead of a second field. Rationale: readings are ordered; one number is enough to replay a brief.
- Decision: the note is a conflict line. Rationale: those are printed by generate and kept with the project already.
