# Contract: combined acceptance (MG-3359)

previewCombined(service, target, parts) - reads only.
- cand.combined.parts: 0 or more than 8 parts.
- previewSelection errors of any part (cand.partial.selection, verifyCandidate errors, ws.*).
- ws.service.stale: parts previewed against different heads.
- Problems (not errors): each part's MG-508 problems; overlap (code name "overlap"); fold conflicts.

acceptCombined(person, preview, confirmedHash, label) - writes one version and one decision.
- cand.partial.unsafe, cand.partial.preview, cand.combined.too_long, ws.bridge.branch, ws.service.{stale,locked,read_only}.

One part: same proposed envelope and previewHash as previewSelection.
