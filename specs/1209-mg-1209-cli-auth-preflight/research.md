# Research: MG-1209

## R1 Variable list
- Decision: ANTHROPIC_API_KEY, ANTHROPIC_AUTH_TOKEN, ANTHROPIC_BASE_URL, ANTHROPIC_BEDROCK_BASE_URL,
  ANTHROPIC_VERTEX_BASE_URL, ANTHROPIC_FOUNDRY_BASE_URL, CLAUDE_CODE_OAUTH_TOKEN, CLAUDE_CODE_USE_BEDROCK,
  CLAUDE_CODE_USE_VERTEX, CLAUDE_CODE_USE_FOUNDRY, AWS_BEARER_TOKEN_BEDROCK, plus ANTHROPIC_*_KEY / ANTHROPIC_*_TOKEN.
- Rationale: Claude Code's documented auth/routing variables (amendment v2 section 3 names the first two and
  apiKeyHelper); routing variables also move the run off the subscription.
- Alternatives: refuse every ANTHROPIC_* (too broad, e.g. ANTHROPIC_LOG); the MG-1206 filter still strips all of them.

## R2 apiKeyHelper
- Decision: not an environment variable; covered by --setting-sources project,local in an empty cell folder and by the
  MG-1207 apiKeySource check.

## R3 Binary hash
- Decision: SHA-256 of the program file with a process-wide cache keyed by absolute path, size, mtime.
