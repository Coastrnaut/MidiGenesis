# Research: critique check sources and error rates

- Decision: add the source view beside the check, not into it. Rationale: MG-747 goldens, critic reports and stored commentary checks
  serialise the check. Alternative: new fields in every match; rejected, it changes stored bytes.
- Decision: bars come from the section named by the matched located fact, or from the statement's own bar span when it lies in that
  section; a song-wide metric fact covers all sections' bars. Rationale: facts carry a section, not a bar. Alternative: guess from the
  statement alone; rejected, a wrong place would look measured.
- Decision: false accept and false reject are counted on the MG-701 set by its construction labels. Rationale: the labels never came
  from a checker. Alternative: label stored critiques by hand; needs a person.
- Decision: a production claim keeps `unsupported` when it states a number. Rationale: the stricter reading marks it. The word list is
  fixed: reverb, delay, echo, compression, compressor, equaliser, equalizer, eq, limiter, mastering, stereo width, loudness, mix.
  Alternative: a new label; rejected, it changes an existing result.
- Existing parts not rebuilt: MG-672 stored subset, MG-701 labelled set, MG-748 counterfactuals, MG-749 consistency.
