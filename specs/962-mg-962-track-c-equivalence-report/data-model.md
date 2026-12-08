# Data model: MG-962

- **Report**: status (in-progress | complete), path-map commit (hex id, required for complete), inputs rule,
  registration statement, shared proofs[], orchestration summary (O1..O10 verdict + link), rows[42], path-map
  proposals[], open items[], research checks.
- **Entry row**: entry (E01..E65 as in checklist section 2), features[], log path, log commit, inputs with classes
  (D | S | P | I-intermediate), compared files, counts {identical, within_tolerance, different}, float_order fields
  with proof, failure paths {technical_failure, not_run, not_estimable | n/a}, pinned tests[], revisions {old, new},
  realise (identical | differs | n/a), silent defaults[] (key, class, emitter file:line, old default), raise map[] (old
  site, new record, exit), verdict (pass | deviation | pending), deviation reference (required for deviation; `proposed` until research
  commits the row; pending only while in-progress).
- Rules: pass needs different = 0, all failure paths, all pinned tests, a path-map row; complete needs 0 pending
  orchestration rows and the path-map commit.
