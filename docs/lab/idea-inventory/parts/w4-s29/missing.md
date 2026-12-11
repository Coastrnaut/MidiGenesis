# w4-s29 missing and partly-done ideas

Slice: screening-redteam-C05.csv, -C06.csv, -C07.csv (pin f91f77541). All rows are citation screening records; every idea is about the literature evidence pipeline, not the product. No partly-done rows.

## Screening data quality (tooling)
- R-IDEA-22900 (missing): versions of one work are screened as separate rows, sometimes with conflicting decisions (C06 line 426 off-topic vs line 600 mixed; C07 fsync study included once and excluded once), and repeated editions inflate the supporting count (C07 lines 468-482). Dedupe and reconcile before base rates; extends R-IDEA-22801.
- R-IDEA-22901 (missing): supplements, figure and table DOIs, front matter, mojibake standards, markup titles, impossible years and keyword-only hits sit in the screened-work count. Filter and report as query noise.
- R-IDEA-22903 (missing): templated or blanket exclusion reasons are applied to rows they do not fit (a survey called an attribution method; an on-topic verifiability paper marked off-topic). Audit templated reasons.

## Red-team completeness (research)
- R-IDEA-22902 (missing): opposing or mixed works excluded only because they were not read, verified or retrieved, across all three claims. List them as unread opposing evidence with a note on whether they could change each verdict; extends R-IDEA-22802 and R-IDEA-7573.
- R-IDEA-22904 (missing): in C07, 44 of 55 opposing works are excluded with one blanket reason. Require a per-work reason and a check that the included set is the strongest of the opposing pool.
