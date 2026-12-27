# Contract: the reading of an adherence brief (MG-4254)

1. `midigenesis.brief/1` gains `reading`: a whole number 2..N (N = the newest reading, 3). Absent = 1. Other values:
   `adherence.brief.value` "field 'reading' must be a whole number from 2 to 3; this version does not know how to read
   the brief otherwise" (CLI exit 5; nothing printed on standard output).
   Through MCP `evaluate.adherence` the listed brief schema (`reading`: integer, minimum 2, maximum 3) refuses such a
   value before the brief reader: `mcp.tool.invalid_arguments`, whose issue line names the field's path and `value below minimum 2`,
   `value above maximum 3` or `expected integer, got ...`. Neither refusal gives a reading.
2. `adherence SONG --prompt TEXT` and the studio adherence card read TEXT with reading N.
3. `adherence SONG --brief FILE`, MCP `evaluate.adherence` `brief`, `studio adherence --brief`, `studio auto` and the
   autonomy spec read the brief with its mark (absent = 1).
4. The report's `prompt` object gains `"reading": R`. An unmarked brief whose prompt reading N reads differently gains
   `"reading_note": "note: this brief has no \"reading\" field, so it is read as when it was stored: <differences>;
   add \"reading\": 3 to read it as a new request"`, the differences in the words of ai::earlierReadingDifferences
   (for example `"arp" counts inside "sharp"`).
5. `studio adherence` with a prompt brief gains `"brief_reading": R` after `brief_source`.
6. For unmarked briefs, items, scores, hard violations and asks stay as before; briefs without a prompt are unchanged.
