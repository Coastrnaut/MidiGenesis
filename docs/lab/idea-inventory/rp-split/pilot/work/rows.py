import csv,sys,re
csv.field_size_limit(10**9)
def code(r):
    pre=r["source_path"]+":"+r["lines"]+":"; k=r["row_key"]
    if not k.startswith(pre): return k
    t=k[len(pre):]
    m=re.fullmatch(r"research:R-IDEA-0*(\d+)(?::res(\d))?",t)
    if m: return "i"+m[1]+(".r"+m[2] if m[2] else "")
    m=re.fullmatch(r"[a-z-]+:CS-0*(\d+)",t)
    if m: return "c"+m[1]
    m=re.fullmatch(r"[a-z]+:claude-ledger-crosswalk-(codex|eng)(?:-0*(\d+)(?:-\d+)?)?\.tsv:(\d+)",t)
    if m: return "x"+(m[2] or ("c" if m[1]=="codex" else "e"))+":"+m[3]
    m=re.fullmatch(r"codex:codex-wave-0*(\d+):(\d+)",t)
    if m: return "w"+m[1]+":"+m[2]
    m=re.fullmatch(r"eng:claude-ledger-crosswalk-eng-e1-remainder.tsv:(\d+)",t)
    if m: return "xr:"+m[1]
    m=re.fullmatch(r"eng:eng-e1-remainder-receipts:(\d+)",t)
    if m: return "e1:"+m[1]
    return t.split(":",1)[1] if t.startswith("codex:") else t
def load(rp):
    return list(csv.DictReader(open(f"C:/GIT/MidiGenesis/.claude/worktrees/research-paper/docs/lab/paper/findings/{rp}.tsv",encoding="utf-8",newline=""),delimiter="\t"))
if __name__=="__main__":
    rp,a,b=sys.argv[1],int(sys.argv[2]),int(sys.argv[3])
    rows=load(rp); kept=[(i+1,r) for i,r in enumerate(rows) if r["subtype"]!="c-none"]
    for j in range(a-1,b):
        n,r=kept[j]; sp=r["source_path"].replace("docs/lab/","~")
        print(f'{j+1}/{n}|{code(r)}|{sp}:{r["lines"]}|{r["subtype"][2:4]}|{r["summary"]}|W:{r["would_change_if"][:30]}')
