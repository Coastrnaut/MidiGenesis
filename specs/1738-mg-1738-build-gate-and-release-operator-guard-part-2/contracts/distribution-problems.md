# Contract: distribution check problem texts (MG-1738)

- `claim <id>: no primary licence source (licence_sources needs a project-licence-file, project-licence-page or upstream-author-statement)`
- `claim <id>: licence source <n> is a third-party summary, not a primary licence source`
- `claim <id>: licence source <n> has an unknown licence source kind '<kind>'`
- `claim <id>: licence source <n> needs a non-empty '<field>'` (origin, file)
- `claim <id>: licence source <n> sha256 must be 64 lowercase hex characters`
Exit codes unchanged (0 no problems, 1 problems, 2 unreadable/usage). Self-test pass line unchanged: `distribution self-test: OK`.
