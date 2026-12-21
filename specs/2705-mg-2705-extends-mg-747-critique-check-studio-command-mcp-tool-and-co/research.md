# Research: critique check sources and error rates

- Decision: add the source view beside the check, not into it. Rationale: MG-747 goldens, critic reports and stored commentary checks
  serialise the check. Alternative: new fields in every match; rejected, it changes stored bytes.
- Decision: bars are those of the section the matched fact was measured in; a song-wide fact names no bars. Rationale: facts carry a
  section, not a bar. Alternative: take the bars from the statement; rejected, a claimed place would look measured.
- Decision: false accept and false reject are counted on the MG-701 set by its construction labels. Rationale: the labels never came
  from a checker. Alternative: label stored critiques by hand; needs a person.
- Decision: a production claim keeps `unsupported` when it states a number. Rationale: the stricter reading marks it. The word list is
  fixed: reverb, delay, echo, compression, compressor, equaliser, equalizer, eq, limiter, mastering, stereo width, loudness, mix.
  Alternative: a new label; rejected, it changes an existing result.
- Existing parts not rebuilt: MG-672 stored subset, MG-701 labelled set, MG-748 counterfactuals, MG-749 consistency.
