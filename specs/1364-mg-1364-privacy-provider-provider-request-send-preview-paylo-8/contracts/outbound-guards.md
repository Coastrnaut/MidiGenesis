# Contract: outbound request guards

- `SendOutcome ApiVerbRoute::resend(projectId, callId, resendKey, text)`; refusal codes `route.api.resend_not_uncertain`,
  `route.api.resend_no_key`, `route.api.resend_used`; every refusal has providerCalled false.
- `PayloadAudit auditPayload(const StructuredRequest&, const PayloadDeclaration&)`;
  `const PayloadDeclaration& declaredPayloadFor(std::string_view role)`.
- `PrivacyFilteredProvider::send` refuses `privacy.payload_undeclared` ("undeclared request fields: <names>; nothing was sent").
- `int intentConflicts(const PrivacyPolicy&)`; `const std::vector<std::string>& intentWords()`.
- Test names: `backlog.cap_0078.ac01_allow_keyed_resend_only_idempotency` .. `backlog.cap_0078.ac06_refuse_relaying_host_side_channel` (ledger names, truncated as in the ledger).
