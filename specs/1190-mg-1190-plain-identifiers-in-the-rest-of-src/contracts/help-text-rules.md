# Contract: help-text rules

1. A round-prefixed plan id or "Round N" in help or description text is replaced by a plain name of the thing
   ("the R6-004 freeze" -> "the frozen brief set"); the meaning stays.
2. Command, option and tool names, option values and schema ids in help text are not changed.
3. After any help-text change the command catalog page is regenerated with its documented command and its check passes.
4. Comments follow MG-1189's `comment-rules.md` unchanged.
