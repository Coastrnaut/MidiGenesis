"""RP-400: which ids does a stored version keep? Also RP-398: one proposal accepted twice. The model is the program's own mock."""
import json, re
from common import fresh, read_project, run, song, write_project

WS = "midigenesis_ws.exe"
WANTED = {"song": "wsp_", "version": '"id": "rev_', "parent version": '"parents"', "author": '"author"', "program version": '"engineVersion"',
          "program build (commit)": '"(sourceRevision|commit|gitCommit|build_id|sourceCommit)"', "model": "FIX-MODEL|mock", "role": "bass_specialist"}


def studio(folder, *args):
    code, text = run(WS, "studio", *args, "--project", folder / "s", "--json")
    try:
        return code, json.loads(text[:text.rindex("}") + 1])
    except ValueError:
        return code, {"text": text}


def missing(text):
    return [name for name, pattern in WANTED.items() if not re.search(pattern, text)]


f = fresh("ids")
write_project(f / "a.mgproj", song())
run(WS, "import", f / "a.mgproj", "--into", f / "s", "--format", "mgproj")
token = studio(f, "history", "list")[1]["result"]["revisions"][0]["token"]
run(WS, "export", f / "s", "--out", f / "now.mgproj")
changed = read_project(f / "now.mgproj")
changed["tracks"][1]["notes"][0][3] += 1
call = {"id": "call_1", "name": "song_propose", "input": {"base_revision": token, "score": json.dumps(changed), "reason": "bass change"}}
script = {"format": "mg.mock_script", "version": 1, "name": "fixture", "replies": {"format": "mg.authored_replies", "version": 1, "replies": [
    {"text": "", "stop_reason": "tool_use", "tool_calls": [call]}, {"text": "one proposal", "stop_reason": "end_turn"}]}}
(f / "m.json").write_text(json.dumps(script))
code, answer = studio(f, "role", "run", "bass_specialist", "--task", "raise the first note", "--provider", "mock:" + str(f / "m.json"))
print("role run", code, json.dumps(answer)[:1500])
code, listed = studio(f, "proposals", "list")
print("proposals", json.dumps(listed["result"])[:1500])
number = listed["result"]["proposals"][0]["id"]
head = studio(f, "snapshot")[1]["revision"]
for attempt in (1, 2):
    code, answer = studio(f, "proposals", "accept", number, "--base", head)
    print("accept", attempt, "exit", code, json.dumps(answer.get("error") or answer["result"])[:700])
revisions = studio(f, "history", "list")[1]["result"]["revisions"]
print("versions", len(revisions), "wanted 3")
twice = f / "twice.json"
twice.write_text(json.dumps([{"op": "move", "notes": [60], "delta_pitch": 1}]))  # planted: the accepted change is stored once more
studio(f, "edit", "apply", "--ops", str(twice), "--base-revision", revisions[0]["id"])
print("PLANTED (change stored again): versions", len(studio(f, "history", "list")[1]["result"]["revisions"]), "wanted 3")
print(json.dumps(revisions[0], indent=1))
shown = json.dumps(studio(f, "revision", "show")[1], indent=1)
print("revision show", shown)
everything = json.dumps(revisions[0], indent=1) + shown + json.dumps(studio(f, "info")[1])
print("info", json.dumps(studio(f, "info")[1])[:900])
print("missing ids in history list and revision show:", missing(everything))
print("PLANTED (author taken out):", missing(everything.replace('"author"', '"x"')))
print("the candidate itself:", json.dumps(studio(f, "revision", "show", "--revision", number)[1]["result"], indent=1))
print("search by model:", json.dumps(studio(f, "history", "search", "--model", "mock"))[:700])
