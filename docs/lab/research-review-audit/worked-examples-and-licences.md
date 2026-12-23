# Published worked examples for three intervals, and licence notes (RP-415, RP-791)

Date: 2026-12-23 (EST). Product code read at main c5a5429958. No product program was run.

## Plan, written before any example or record was looked up

**Part 1.** Methods found by reading the code: the paired difference uses Newcombe's methods 8 and 10; the Hodges-Lehmann
interval comes from the ordered pair averages with exact signed-rank probabilities (and, in one command, a bootstrap instead);
the single proportion uses the Wilson score interval without continuity correction and Clopper-Pearson.
For each I look for a published source that prints the input and the interval. A match needs the same continuity and zero rule, and
my own calculation, written from the definition, must equal the printed limits at the precision printed. A neighbouring method
is reported as such and is no match.

**Part 2.** Seen before this plan: the generated register (`sources.json`) has no work without a licence statement, because
`doc3-licences.tsv` was filled earlier today. What has no usable note is counted by script: works the papers cite outside the
register, and rows marked "none found". Those come first. After them, works whose only note is an OpenAlex label are compared with
the arXiv or Crossref record, up to 60 works or 10:25. Three works with a known licence are asked first as the method check.

**Part 2, choice of works, fixed before any request.** 13 works cited outside the register (`CITED_ONLY` in `build_sources.py`) and
Newcombe 1998; then the works whose row says "none found"; then, up to 60 in all, a random draw (seed 20261223) from the 292 works
whose only note is an OpenAlex label: three of the arXiv copies for every two of the publisher copies (doi.org).
