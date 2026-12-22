# Contract: MG-2528 additions to the MG-484 dispatcher

- `OutboundSummary outboundSummary(const ai::StructuredRequest&, const ai::ProviderProfile&)`: pure, no content.
- `RoutedDispatcher::dispatch`: remote send -> record.outbound set before send. profile_unavailable -> result.keptRequest,
  keptDigest, record.nextStep. Failed local dispatch (not cancelled) -> one extra suggestion record when a remote profile
  exists and none was suggested for that role yet. Codes unchanged: routing.offline, routing.unknown_role,
  routing.profile_missing, routing.profile_unavailable, routing.provider_missing.
- `dispatchRecordToJson`: new keys `outbound`, `next_step`, `suggestion` only when set.
- qt `ConsentRequest::outboundFields` is not part of `consentKey`; `describeConsentRequest` appends "Sends: ..." lines.
