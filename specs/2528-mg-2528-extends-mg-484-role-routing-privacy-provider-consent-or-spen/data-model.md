# Data model: MG-2528

- OutboundSummary { profileId, remote (bool), fields: [{name, count}], tools: [names], explanation (fixed) }.
- DispatchRecord (MG-484) + optional: outbound (OutboundSummary, remote sends only), nextStep {reasonClass, text}
  (profile_unavailable only), suggestion {remoteProfileId} (suggestion entries only, sent=false). JSON keys written only
  when set, so older records and their readers are unchanged.
- DispatchResult (MG-484) + optional keptRequest (StructuredRequest) and keptDigest (64 lowercase hex), profile_unavailable only.
- Reason classes: not_running | not_configured | consent_declined | other.
