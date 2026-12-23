# Contract: MG-1365

- Proxy: an admitted remote request uses no proxy unless its allowlist entry has `useSystemProxy`; loopback never.
- Refusal codes: `proof_e.no_local_read` ("the sentence was not read locally first; nothing was sent");
  `studio.usage.output_budget` ("--output-budget must be 0 or 1 to 65536").
- Test names: `backlog.cap_0079.ac01_close_redirect_proxy_allowlist_bypas`,
  `backlog.cap_0079.ac02_process_free_text_locally_before_clo`, `backlog.cap_0079.ac03_set_role_call_token_limit_budget`.
