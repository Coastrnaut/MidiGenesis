# Emulates governance.no_round_wording's live-line test (tools/repo_check/checks/round_wording.cpp, plain string search):
# whole words of research-terms.txt, joined prefixes of engineering-joined-terms.txt, minus other-meaning phrases.
import sys, re
W = "round rounds round0 round1 round2 round3 round4 round5 round6 round7 round8 round9 round10 round11 round12 round13 round14 round15 round16 round17 round18 round19 round20 r5 r6 r7 r8".split()
J = "r5_ r6_ r7_ r8_ round_ rounds_ round3_ round4_ round5_ round6_ round7_ round8_ r8f".split()
O = ["round(", "math.round", "[math]::round(", "round trip", "round-trip", "round-robin", "round robin", "round number", "round up", "round down", "rounds to", "round_trip", "round like"]
wc = lambda c: c.isalnum() or c == "_"
def hits(line):
    low = line.lower(); out = []
    for w in W:
        i = low.find(w)
        while i >= 0:
            a = low[i - 1] if i else " "; b = low[i + len(w)] if i + len(w) < len(low) else " "
            if not wc(a) and not wc(b): out.append((i, w))
            i = low.find(w, i + 1)
    for j in J:
        i = low.find(j)
        while i >= 0:
            a = low[i - 1] if i else " "
            if not a.isalnum(): out.append((i, j))
            i = low.find(j, i + 1)
    live = []
    for i, w in out:
        if any(k <= i < k + len(p) for p in O for k in [m.start() for m in re.finditer(re.escape(p), low)]): continue
        live.append(w)
    return live
def live_lines(text): return sum(1 for l in text.split("\n") if hits(l))
if __name__ == "__main__":
    for p in sys.argv[1:]: print(p, live_lines(open(p, encoding="utf-8").read()))
