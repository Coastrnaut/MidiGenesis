# Research: MG-1206

## R1. Process API
- Decision: QProcess in the Qt service layer.
- Rationale: it can replace the whole child environment (allow-list), stream output with an idle limit, and be stopped
  on cancel; `mg::platform::runBounded` (MG-1027) only adds variables to the inherited environment and has no idle limit
  or cancel, so a credential variable of the parent would reach the child.
- Alternatives: runBounded (rejected for the reason above); a new platform seam (rejected: larger change, not needed).
- Known limitation: QProcess stops the direct child only. Claude Code's MCP servers (group B) run over standard input
  and output and end when that closes; a process-tree stop is noted for group B.

## R2. Isolation set (research amendment v2 section 3, owner Q8)
- Flags: `--tools ""`, `--setting-sources project,local`, `--settings {"disableAllHooks":true}`,
  `--disable-slash-commands`, `--disallowedTools Skill,Agent`, `--permission-mode dontAsk`, `--no-session-persistence`,
  `--strict-mcp-config`, `--include-hook-events`.
- Variables: `CLAUDE_CODE_DISABLE_CLAUDE_MDS=1`, `CLAUDE_CODE_DISABLE_AUTO_MEMORY=1`,
  `CLAUDE_CODE_DISABLE_NONESSENTIAL_TRAFFIC=1` (gap analysis 2.6), `DISABLE_AUTOUPDATER=1` (gap analysis 2.5).
- The cell folder holds no `.claude/` folder (it is new and empty).

## R3. Command-line size
- Decision: system prompt cap 24,000 bytes; user prompt on stdin.
- Rationale: Windows CreateProcess limit 32,767 characters; the rest of the command line is under 1,000 characters.

## R4. Windows environment names
- Decision: allow-list comparison by upper-cased name; the child gets the parent's spelling.
