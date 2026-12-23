"""Silent case 5 in the full answers: joined texts, extra replies, and every text part of the recorded answer (stream.jsonl)."""
import os,json,collections
from aftereos import look
R="C:/GIT/MidiGenesis-tmp/f200"; kinds=collections.Counter(); hits=[]; multi=collections.Counter(); types=collections.Counter()
for p in open("attempts.txt",encoding="utf-8").read().split("\n"):
    for f in ("joined.txt","reply-1.txt","reply-2.txt","reply-3.txt"):
        q=f"{p}/{f}"
        if os.path.isfile(q):
            r=look(open(q,encoding="utf-8",errors="replace").read()); kinds[(f if f=="joined.txt" else "reply-N.txt",r[0])]+=1
            if r[0] not in("nothing","no end line"): hits.append((q,)+r)
    s=f"{p}/stream.jsonl"
    if not os.path.isfile(s): continue
    parts={}
    for line in open(s,encoding="utf-8",errors="replace"):
        try: o=json.loads(line)
        except ValueError: types["unreadable line"]+=1; continue
        types[o.get("type")]+=1
        if o.get("type")=="assistant":
            m=o["message"]
            for b in m.get("content",[]):
                if b.get("type")=="text": parts.setdefault(m.get("id"),[]).append(b["text"])
    text=["".join(v) for v in parts.values()]
    multi[len(text)]+=1
    r=look("\n".join(text)); kinds[("whole answer",r[0])]+=1
    if r[0] not in("nothing","no end line"): hits.append((s,)+r)
for k,v in sorted(kinds.items()): print(v,k)
print("text parts per answer",sorted(multi.items())); print(types.most_common(8))
open("hits.tsv","w",encoding="utf-8",newline="\n").write("\n".join("\t".join(map(str,h)) for h in hits))
print(collections.Counter((h[1],h[2]) for h in hits))
for h in hits[:30]: print([str(x)[-60:] for x in h])
