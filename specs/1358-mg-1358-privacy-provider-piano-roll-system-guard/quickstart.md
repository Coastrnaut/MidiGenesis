# Quickstart: MG-1358

```text
ctest --preset agent-ninja-release -R "backlog\.cap_0072\.|^test_redirect_allowlist$|^test_netpolicy$|^test_cloud_regression$"
```

Expected: pass. Redirects (301/302/307/308) to a host outside the allowlist, to a relay host and to an allowlisted host
are all refused with the target named and judged; the second fake server gets no connection; relay spellings are refused
and look-alikes are not.

Planted failure: leaving the redirect target unjudged (first host only) fails the check.
