# Research: MG-3684

## R1 What the acceptance's coverage clause can mean
- Decision: read it as lead coverage (titles with a scored, pinned lead: 0 -> 196 of 200; 4 reported unscored).
- Rationale: measured on build-proto-fc13860d5, composite coverage is 0.60 on 200/200 titles with or without
  `--lead-lane LEAD`; the excluded terms are harmony.chord_tone_ratio, longform.energy_arc_fit,
  longform.theme_recurrence, none of them lead terms. The lead changes the melody terms' lane (001: 0.468 -> 0.587).
- Alternatives: change the industrial profile so coverage rises (MG-3683's scope, rejected here).

## R2 Where the map comes from
- Decision: Music's proposed table (sha256 418f6e01cdf08c5b7f7a0ca8d35b8d6afb5ee27b842a565a6b19e7b698cbf8f5), checked
  locally: 196 titles have a `SOUND LEAD` line and `analyze --lead-lane LEAD` exits 0 on each; 009, 049, 070, 170 have
  no such line and stay `unknown`. Each row carries the sha256 of the title's O chart (source.txt) as read.
- Alternatives: derive leads for the 4 by heuristics (rejected: never guessed).

## R3 How the product carries the file
- Decision: a manifest row of a new kind `factory.leadmap`, mode embed, routed to the MG-3654 embedded text table;
  the core looks it up by id `factory.leadmap.industrial` and hashes the bytes itself (sha256 equals the manifest's,
  which configure already checks).
- Alternatives: read the file at run time (rejected: the core reads no resource files; the installed product has no
  repo); a separate generated source (rejected: the existing table already serves embedded text).

## R4 Unknown titles in the analysis
- Decision: pass a lead lane that names no lane so no lead row is measured; the melody terms become unknown and the
  composite excludes them (honest lower coverage). The lead check that refuses a non-sounding lane runs only for a
  mapped lane.
- Alternatives: refuse the analysis (rejected: Music needs the rest of the report for ranking).

## R5 accept.py
- Decision: `lead: "map"` is resolved at contract load from resources/factory/industrial/lead-lanes.tsv (path from the
  manifest row), after checking the bytes' sha256 against the manifest; unknown/absent/stale/funk/bad title ->
  `error` verdict with a reason. The resolved lane replaces `map` for every later use, and the verdict gains
  `lead_map`.
