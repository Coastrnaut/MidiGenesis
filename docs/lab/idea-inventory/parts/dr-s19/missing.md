# dr-s19 missing and partly-done ideas

Slice: docs/lab/paper/screening.csv (direct read at f91f77541, lines 1-1209). These are literature screening decisions, not run results.

## Paper evidence record
- R-IDEA-41900 (partly done): contrary entries are still marked "awaiting re-review" in redteam-register.md. Counted links do have independent reviews.
- R-IDEA-41901 (partly done): about a dozen candidate links handed to the lead (not merged, pending lead decision) have no single place that records the decision.
- R-IDEA-41903 (missing): screening rows that replace earlier rows say so only in free text. Whether a supersedes column is worth adding depends on whether RP-189 keeps the file.
- R-IDEA-41904 (partly done): the Theme Transformer label mismatch is fixed, but integrate.py does not flag worker and review directness labels that differ.
- R-IDEA-41905 (partly done): the date-id mismatch of arXiv 2609.04217 is still unexplained, so the work is kept as supplementary only.

## Paper method and limits
- R-IDEA-41902 (partly done): SOURCES.md records open-access status for cited works, but no count or list of unread, paywalled or bot-blocked leads is reported. Some of those leads are possible contrary evidence.

## Export
- R-IDEA-41906 (partly done): MusicXML export reports what it skips (MG-102), but with no reader there is no round trip, so losses on re-import (grace-note dynamics, repeats, notation objects) are not measured. MG-774 dropped its MusicXML secondary for the same reason.

## Generate
- R-IDEA-41909 (partly done): swing is a fixed offbeat ratio plus a laid-back profile. Downbeat delay and swing that changes with tempo, which the screened jazz study links to rated swing, are not offered.
- R-IDEA-41910 (missing): no study compares how often local Qwen and the hosted API give byte-identical output for identical requests.
