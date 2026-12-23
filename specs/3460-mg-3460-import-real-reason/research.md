# Research: MG-3460

## R1 How to tell "not MIDI at all"
- Decision: the file's first four bytes are not `MThd`.
- Rationale: the reader itself refuses such a file with `midi.bad_header` "missing MThd chunk"; checking the signature
  directly avoids depending on the reader's message text. A file with the signature but a bad header length is a MIDI
  file with a fault, so it gets the real reason.
- Alternatives: map reader codes to "not MIDI" (fragile when codes change).

## R2 Which error to show
- Decision: the lenient open's error (the final reason).
- Alternatives: the strict error (may differ from why the file finally could not open).

## R3 Fixtures
- Decision: a header with SMPTE division (`midi.smpte_division`) and a format 2 header (`midi.unsupported_format`), both
  refused in lenient mode too; a text file for the non-MIDI case.
- Note: a track that ends too early opens in lenient mode with the damaged-file question (MG-1604), so it is not a
  refusal fixture; the ledger's example is covered by the general rule.
