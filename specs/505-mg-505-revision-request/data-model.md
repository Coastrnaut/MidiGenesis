# Data model: MG-505 Revision request

## Correction request (MG-456, reused)
Region instruction blob + `candidate.correction` event (parent, instruction hash, base revision, actor user).

## `revision.request` event (subject = task id)
{schema mg.revision.request/1, correction (MG-456 request id), parent, route offline|provider, text (1..2000 bytes),
fromBar, toBar, tracks, notes, providerProfile ("offline" for offline), model (<= 128 bytes), mock, payloadHash
(SHA-256), included ["annotation", "preference_reasons"], typedEdit {kind, amount} | exactEdit (note patch), actor user}.

## `revision.dispatch` event
{schema mg.revision.dispatch/1, request, payloadHash, providerProfile, rerun, consent true, actor user}.

## `revision.result` event
{schema mg.revision.result/1, request, outcome stored|refused|failed, child (record hash or ""), code, dispatch?}.

## States (derived)
saved (no dispatch, no result) -> uncertain (a dispatch without a later result) -> stored | refused | failed (final).

## Payload `mg.revision.payload/1`
{schema, request, region (MG-453 payload: instruction, scope, context with in-scope notes, omitted counts),
personNote? (only when included), preferenceReasons? [{preferredThisCandidate, noPreference, reason}] (only when included)}.
