# RP-224: plain-English pass on research living docs (measuring stick and plan)

Research draft, 2026-12-10 (EST). New files only: no existing doc was edited, moved or renamed; not committed (the
research lead commits).

Owner basis (verbatim, PM relay, 2026-12-10 18:11 EST): "the repo needs to be easier to read and understand, it
shouldnt expect an understanding of regex to understand, it should only require english and basic programming skills"

## Files

| File | What it is |
|---|---|
| [checklist.md](checklist.md) | the 10 yes/no checks a target doc must pass |
| [baseline.tsv](baseline.tsv) | counts per target doc before any rewrite, at commit b5f1fae94 |
| [review-form.md](review-form.md) | non-writer reader review (Part A) and numbers-and-claims diff review (Part B) |
| [glossary-proposal.md](glossary-proposal.md) | research terms with plain definitions, input to engineering MG-1169 |

## Targets and blockers

The targets are research's 11 topic files after the document cut (RP-189 merge map, section 3). The 8 kept records
(R1..R8 there) are frozen or registered and are never reworded.

| Target | Path | Words | Blocked by |
|---|---|---:|---|
| T1 | docs/lab/paper/README.md | 1,275 | its last RP-223 wave; RP-235 |
| T2 | docs/lab/paper/manuscript.md | 33,220 | same |
| T3 | docs/lab/paper/technical-report.md | 32,412 | same |
| T4 | docs/lab/paper/assertionoutline.md | 80,090 | same |
| T5 | docs/lab/paper/experiments.md | 12,446 | same |
| T6 | docs/lab/paper/deviations.md | 10,408 | same; also a registration file: only appended rows may change, so the rewrite covers its introduction only |
| T7 | docs/lab/paper/SOURCES.md | 28,151 | same; RP-234 rename to sources.md first |
| T8 | docs/lab/paper/reviews.md | 7,293 | same |
| T9 | docs/lab/paper/candidate-studies.md | 13,111 | same |
| T10 | docs/lab/paper/findings-backlog.md | 8,733 | same |
| T11 | docs/lab/songwriter-guide.md | 1,510 | same |

Glossary links in every target wait on MG-1169 (engineering; no spec or named owner yet).

Suggested order once unblocked: smallest and most-read first (T1, T11, T5, T10, T8, T9, T6), then the large ones
(T7, T3, T2, T4). T4 has 1,014 sentences over 30 words, mostly long single-line items, so it needs the most work.

State of each target: waiting (blockers open) → ready → rewritten → reviewed → passed (every check yes, reader PASS,
diff review PASS). A FAIL returns it to rewritten.

## Baseline method (in words)

A throwaway read-only script in a scratch folder (never committed) read each target at commit b5f1fae94:

- **Words and lines**: whitespace-separated words, all lines.
- **Sentences over 30 words**: prose lines only (not tables, headings or fenced code), joined and split after a full
  stop, question mark or exclamation mark; a piece over 30 words counts. A long list item without a full stop counts
  as one long sentence, which inflates T4.
- **Regex-like items**: looked only inside inline code and fenced code, for these markers: a backslash followed by one
  of the letters d, s, w or b; a dot followed by a star or plus sign; a caret right after an opening bracket or quote;
  a bracketed character range such as zero to nine or a to z; a question mark right after an opening parenthesis; a
  dollar sign closing a quoted pattern. A first, broader pass over all text gave hundreds of false hits from bold and
  italic markers and Windows paths, so plain prose was excluded. The one hit left (T3 line 1148, a wildcard name
  ending in a dot and star) is a true pattern. None of the targets asks the reader to type a test-selection pattern;
  such commands sit in other docs (for example `docs/lab/paper/baseline.md` line 218), which RP-227 covers.
- **Abbreviations**: words of two or more capitals (optionally followed by digits), or one capital followed by digits.
  A first use counts as defined when the same line puts it in brackets, follows it with a colon, an equals sign, "is"
  or "means", or makes it bold. Common words (USD, EST, MIT, PDF, JSON, URL, OK) were skipped.

Hand check of the abbreviation flags (15 first flags): 9 were real project short forms used before any definition
(RC1, X1, X8, RP, X06, LLM, MIDI and others), 5 were common words that still need one glossary link (AI, PDFs, DOIs,
URLs) and 1 was a false hit (a file name in capitals, README). So the "without nearby definition" column is an upper
bound for strict misses but a fair count of places that need a definition or a glossary link.
