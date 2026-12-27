# Data model: MG-2528

- OutboundSummary { fields: [{name, count}], tools: [names] }; JSON {"fields": {name: count}, "tools": [names]}.
- DispatchRecord (MG-484) + optional: outbound (OutboundSummary, every job for a server that is not this computer, also when it was not sent), nextStep {reasonClass, text}
  (profile_unavailable only), suggestedProfile (suggestion entries only, sent=false). JSON keys written only
  when set, so older records and their readers are unchanged.
- DispatchResult (MG-484) + optional keptRequest (StructuredRequest) and keptDigest (64 lowercase hex), profile_unavailable only.
- Reason classes: not_running | not_configured | consent_declined | other.
