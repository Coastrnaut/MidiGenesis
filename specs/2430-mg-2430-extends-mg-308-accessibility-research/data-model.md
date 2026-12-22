# Data model: MG-2430

**AiChangeFacts** (Qt-free): role (string), tracks (changed track names, in song order), firstBar, lastBar (1-based,
0 when no note changed), author (label: "<provider> <model>", "<provider> <model> (mock)" for a scripted mock, or "offline engines"), version (unsigned, 0 = unknown: the version part is left out).

**Rules**: at most three track names, then "and N more"; bars "bar N" or "bars A-B"; no notes changed: "song settings";
the text holds no prompt, response, key, token or path (only the fields above).
