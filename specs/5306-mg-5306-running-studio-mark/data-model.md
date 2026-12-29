# Data Model: MG-5306

## Run file

- Place: `<folder>/running/`, where `<folder>` is the studio's Claude API folder (`claude-api` in the application data folder).
- Name: `<start ms>-<token>.run`; start ms is 1 to 18 digits (the studio's start in ms since 1970), token is 24 lower-case hex
  digits drawn at random per studio. Content: empty.
- Any other name in the folder is a stray file: passed over, never removed (FR-002).

## Running mark

- The run file plus the named lock `mg-claude-api-run-<16 hex of sha256(limit lock name | token)>`.
- Lifetime: from the studio's first send in the folder until its process ends (FR-001). Held by the process's holding thread.
- State: running (lock held by its studio) → ended (lock free, the process is gone) → removed (its file deleted beside a give-back
  or when another studio marks itself, FR-004/FR-005).
