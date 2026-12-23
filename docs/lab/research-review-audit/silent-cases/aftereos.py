"""Silent case 5: what stands after the first END OF SONG line of a reply? The reader does not read it (chart_reader.cpp:515).
Usage: python -I -X utf8 aftereos.py --test | python -I -X utf8 aftereos.py FILE_LIST OUT.tsv   (one reply file per line in FILE_LIST)"""
import sys
# Words that begin a chart line. Music lines are those that would place or change notes.
HEAD = {"CHART","SONG","TEMPO","METRE","SEED","KEY","PART","SOUND","LAYER","SWING","CHORDS","LANE","PPQ","MAP"}
MUSIC = {"PAT","SECTION","BAR","G","M","S","N","H","BEND","DIP","SWELL","CC","TAKE","PLAY","CLEAR","PUMP","PROGRAM"}
def look(text):
    lines = [l.split("#")[0].strip() for l in text.replace("\r\n", "\n").split("\n")]
    ends = [i for i, l in enumerate(lines) if l.upper() == "END OF SONG"]
    if not ends: return "no end line", 0, 0, 0, ""
    after = [l for l in lines[ends[0] + 1:] if l and not l.startswith("```") and l.upper() != "END OF SONG"]
    if not after: return "nothing", len(ends), 0, 0, ""
    words = [l.split(None, 1)[0] for l in after]
    pats, secs = words.count("PAT"), words.count("SECTION")
    chart = [l for l, w in zip(after, words) if w in HEAD | MUSIC]
    before = {l for l in lines[:ends[0]] if l}
    if pats + secs == 0: kind = "chart-like lines, no PAT or SECTION" if chart else "remark only"
    elif "SONG" in words or "CHART" in words: kind = "song starts again"
    else: kind = "chart lines left out"
    new = sum(1 for l in chart if l not in before)   # lines that the read part does not already hold
    return kind, len(ends), len(chart), new, after[0][:80].replace("\t", " ")
if __name__ == "__main__":
    if sys.argv[1] == "--test":
        song = "SONG A\nTEMPO 100\nPAT a BASS 1\nM C2 4\nSECTION v 1\nBASS a\nEND OF SONG\n"
        for text, want in [(song, "nothing"), (song + "```\n", "nothing"), (song + "I hope you like it.\n", "remark only"),
                           (song + "PAT b LEAD 1\nM C4 4\nEND OF SONG\n", "chart lines left out"), (song + song, "song starts again"),
                           (song.replace("END OF SONG\n", ""), "no end line"), (song.replace("END OF SONG", "End of song # done"), "nothing")]:
            got = look(text); print("ok " if got[0] == want else "BAD", want, got)
        sys.exit()
    with open(sys.argv[2], "w", encoding="utf-8", newline="\n") as out:
        out.write("file\tkind\tend_lines\tchart_lines_after\tnew_lines_after\tfirst_line_after\n")
        for p in open(sys.argv[1], encoding="utf-8").read().split("\n"):
            if p.strip(): out.write("\t".join([p] + [str(x) for x in look(open(p, encoding="utf-8", errors="replace").read())]) + "\n")
