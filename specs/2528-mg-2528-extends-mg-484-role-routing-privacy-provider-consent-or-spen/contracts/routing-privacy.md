# Contract: MG-2528 additions to the MG-484 dispatcher

- `ai::OutboundSummary ai::outboundSummary(const ai::StructuredRequest&)`: pure, no content; `outboundSummaryText` is its sentence.
- `RoutedDispatcher::dispatch`: remote job -> record.outbound set before consent and send. profile_unavailable -> result.keptRequest,
  keptDigest, record.nextStep. Failed local dispatch (not cancelled, no declined consent) -> one extra suggestion record when a remote profile
  exists and none was suggested for that role yet. Codes unchanged: routing.offline, routing.unknown_role,
  routing.profile_missing, routing.profile_unavailable, routing.provider_missing.
- `dispatchRecordToJson`: new keys `outbound`, `nextStep`, `suggestedProfile` only when set.
- qt `ConsentRequest::outboundFields` is not part of `consentKey`; `describeConsentRequest` prints each line after "Data sent".
