"""Repeats the 20,000 rule of the privacy filter (capText, privacy.cpp:57-64) on made-up requests. No product code runs."""
import json
CAP, MARK = 20000, " [truncated]"
def cap(s): return s if len(s) <= CAP else s[:CAP - len(MARK)] + MARK
note = {"contextOnly": False, "duration": 240, "id": 1234, "locked": False, "pitch": 60, "start": 15360, "track": "Lead Guitar", "velocity": 100}
size = len(json.dumps(note, separators=(",", ":"))) + 1
print("one note in the Regenerate payload:", size, "bytes; notes that fit in", CAP, ":", CAP // size)
payload = json.dumps({"action": "regenerate", "region": {"context": {"notes": [note] * 400}}, "text": "darker", "seed": 1}, separators=(",", ":"))
sent = cap(payload)
try: json.loads(sent); print("400 notes: still readable JSON")
except ValueError: print("400 notes:", len(payload), "bytes, sent", len(sent), "- no longer readable JSON; the words of the person are", "in" if "darker" in sent else "not in", "the sent text")
verb = "VERB section_edit\nSENTENCE\nmake it darker\nEND SENTENCE\nSONG chart\n" + "x" * 30000 + "\nEND SONG\nFORMAT\nReply with one block"
print("AI verbs, song of 30,000 bytes: FORMAT part sent:", "FORMAT" in cap(verb), "; END SONG sent:", "END SONG" in cap(verb))
small = "VERB section_edit\nSONG chart\n" + "x" * 5000 + "\nEND SONG\nFORMAT\nReply"
print("control, song of 5,000 bytes: FORMAT part sent:", "FORMAT" in cap(small))
