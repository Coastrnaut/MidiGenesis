# H1 staging: RT command pack for runbook v3 and dry-run checklist v3

Writer: research (doc-only command-pack writer; this session wrote none of the runbook, the checklist, the scripts, the
grammar, the F16 table, the trace or any RT record).
**Status: staged.** Written 2026-12-11 00:13 EST, doc-only, outcome-blind. LF line ends, UTF-8. Nothing here was run
on RC1 data; the controls quoted were recomputed on research/paper blobs only.

**What this is.** For every RT check of `h1-staging/h1-runbook-v3.md` (4a-4f, 7a-7c, the 9d recompute before push) and
every RT dry run of `h1-staging/dry-run-checklist-v3.md` (R1-R13): the exact commands, the shell, the inputs, the PASS
output, what counts as FAIL, and the record line RT writes. The runbook and the design govern; where this pack and the
runbook differ, the runbook governs and RT reports the difference. Rulings read: §134-§149 of
`rulings-2026-12-10.md`; §146 (latency per build; timeout denominator; byte copy in the scanned part) post-dates the
runbook and is applied where named. Note `h1-runbook-v3-note-001.md` is applied (P10 blob `edaa92a5…`; four builds).

## 0. Conventions

### 0.1 Shell

Every command below is **Git Bash** (`C:\Program Files\Git\bin\bash.exe`) unless the line says **PowerShell**. Only R6
uses PowerShell. Never hash through a PowerShell pipe or `>` (runbook §0, M-f). In Git Bash, `sha256sum` prints
`<hex> *-`; every hash command below ends with `| cut -c1-64` so the output is the 64 hex characters alone. Temporary
files come from `mktemp` / `mktemp -d`. No command here lists or searches a path containing "holdout"; every listing is
per named folder. No command uses a regular expression: `grep` is always `-F` (fixed text), `-x` means "the whole line".

### 0.2 Variables (set once per session, values copied from committed records)

```
R=C:/GIT/MidiGenesis/.claude/worktrees/research-paper     # research/paper worktree (read only for RT)
H=docs/lab/research-review-audit/agents-1210b/h1-record    # record folder
F=docs/lab/research-review-audit/agents-1210b/b105/part-1-design-v7.1.md
S=scripts/experiments/study400
OUT=<RT's own MidiGenesis-out clone>      # after: git -C "$OUT" fetch --all --no-tags
PIN=<40 hex, from $H/el-pin-record.md>
TCUT=<T_cut string, verbatim from $H/t-cut-note.md, form YYYY-MM-DDTHH:MM:00-05:00>
SCRIPTS=<final sha pending: the commit EL cites in $H/el-script-record.md>
ROOTS_COMMIT=<commit of $H/el-roots-record.txt, from el-script-record.md>
MANIFEST_COMMIT=<commit of $H/manifest-pre-h1.txt, from el-script-record.md>
PRELOCK=<any research/paper commit whose blob of $F is 46374fafe68b6c83a46a948d3bb824d74992b3fe>
L=<line count of the roots record, from el-script-record.md; RT recomputes it in 7b>
W=$(mktemp -d)                            # RT's scratch folder for this session
cd "$R"
```

Every `git` command without `-C` runs in `$R`. Every value in angle brackets is copied from a committed record, never
typed from memory.

### 0.3 Two helper functions (copy once into the session)

`h1hash` is runbook 9b. `lockfill` is runbook 7a, unchanged in logic, with labels added to its outputs.

```
h1hash() {  # $1 = blob id, ":$F" or "<commit>:$F"
  t=$(mktemp); git cat-file blob "$1" > "$t"
  echo "CR $(tr -cd '\r' < "$t" | wc -c)"
  echo "AppZ $(grep -c -F -x '## Appendix Z (not hashed)' "$t")"
  n=$(grep -n -F -x '## Appendix Z (not hashed)' "$t" | cut -d: -f1)
  echo "bytes $(head -n $((n-1)) "$t" | wc -c)"
  echo "H1 $(head -n $((n-1)) "$t" | sha256sum | cut -c1-64)"
  rm -f "$t"
}
lockfill() {  # $1 = fill blob id (or `git rev-parse :$F`, or `git rev-parse <commit>:$F`); uses $PRELOCK, $F, $L
  p=$(mktemp); s=$(mktemp); git cat-file blob "$PRELOCK:$F" > "$p"; git cat-file blob "$1" > "$s"
  echo "CR $(tr -cd '\r' < "$s" | wc -c)"
  echo "AppZ $(grep -c -F -x '## Appendix Z (not hashed)' "$s")"
  pa=$(grep -n -F -x 'manifest roots: ⟨LOCK⟩' "$p" | cut -d: -f1)
  pb=$(grep -n -F -x 'H1 timestamp (EST): ⟨LOCK⟩' "$p" | cut -d: -f1)
  sa=$(awk 'index($0,"manifest roots: ")==1 {print NR}' "$s")
  sb=$(awk 'index($0,"H1 timestamp (EST): ")==1 {print NR}' "$s")
  echo "pa $pa pb $pb sa $sa sb $sb"
  zp=$(grep -n -F -x '## Appendix Z (not hashed)' "$p" | cut -d: -f1); zs=$(grep -n -F -x '## Appendix Z (not hashed)' "$s" | cut -d: -f1)
  echo "(1) $(head -n $((pa-1)) "$p" | sha256sum | cut -c1-64) $(head -n $((sa-1)) "$s" | sha256sum | cut -c1-64)"
  echo "(2) $(sed -n "$((pb+1)),$((zp-1))p" "$p" | sha256sum | cut -c1-64) $(sed -n "$((sb+1)),$((zs-1))p" "$s" | sha256sum | cut -c1-64)"
  echo "(3) $(sed -n "${sa},$((sa+L-1))p" "$s" | tail -c +17 | sha256sum | cut -c1-64)"
  a=$(mktemp); b=$(mktemp); sed -n "$((pa+1)),${pb}p" "$p" > "$a"; sed -n "$((sa+L)),${sb}p" "$s" > "$b"
  echo "(4) $(wc -l < "$a") $(wc -l < "$b")"
  echo "(5) $(awk 'NR==FNR {x[FNR]=$0; next} x[FNR]!=$0 {c++} END {print c+0}' "$a" "$b")"
  echo "(6) $(awk 'NR==FNR {x[FNR]=$0; next} x[FNR]!=$0 && index(x[FNR],"⟨LOCK⟩")==0 {c++} END {print c+0}' "$a" "$b")"
  echo "(7) $(grep -o -F '⟨LOCK⟩' "$b" | wc -l)"
  echo "(8) $(head -n $((sa-1)) "$s" | grep -o -F '⟨LOCK⟩' | wc -l) + $(sed -n "$((sb+1)),$((zs-1))p" "$s" | grep -o -F '⟨LOCK⟩' | wc -l)"
  rm -f "$p" "$s" "$a" "$b"
}
```

Controls recomputed for this pack on the pre-lock blob `46374faf…` (2026-12-11 00:10 EST): `h1hash "$PRELOCK:$F"` prints
`CR 0`, `AppZ 1`, `bytes 135481`, `H1 66d1fc940532b7a9045b173ea8f155d199cbb349198bcf4a4fabf37e95508b08`; the lock lines
are at 818 (`manifest roots: ⟨LOCK⟩`) and 840 (`H1 timestamp (EST): ⟨LOCK⟩`); Appendix Z is line 1008.

### 0.4 Record lines

Each RT record is a file under `$H/` (dry runs under `$H/dry-run/`) whose **first line is `Writer: RT`**, followed by
the commands as run (shell named) and their printed output, then one **result line** per check in this form:

```
<check id> | PASS or FAIL | <YYYY-MM-DD HH:MM:SS EST> | RT | <the key values named for that check>
```

Time: `TZ=EST5EDT date "+%Y-%m-%d %H:%M:%S EST"` (Git Bash). RT hands the file to research, which commits it unchanged
and names RT as writer in the commit message (runbook §0). A FAIL line is never edited later: a re-check appends a new
line.

### 0.5 Pre-lock hash rule (applies to every check below)

- A commit is `<PRELOCK>` only if `git rev-parse <commit>:$F` prints `46374fafe68b6c83a46a948d3bb824d74992b3fe`. Checks
  compare blobs, never commit ids, so record commits landing in between change nothing (runbook §0).
- `h1hash "<commit>:$F"` on any `<PRELOCK>` must print the four control lines of 0.3. Any other output means the
  commit is not pre-lock: stop.
- Every hash of a git-tracked file is over its **blob** (`git cat-file blob <commit>:<path> | sha256sum`). A
  working-tree file hash is never recorded or compared (runbook §0, rulings §142 B2). Files outside git (the saved models
  page, test seeds) are hashed over their raw bytes with `sha256sum <file>`.
- After a failed 9d, research's restore commit is checked the same way (blob `46374faf…`, H1 control `66d1fc94…`).

### 0.6 Engineering hashing commands (interface pending)

The lead's brief says engineering will move the scripts' hashing into new `mg_evidence` commands `sha256` and
`lane-files`. On 2026-12-11 00:10 EST neither command was found on research/paper HEAD, origin/main or
`run/study400-prep` (searched with `git grep -F lane-files` and `git grep -F "mg_evidence sha256"`), so no documented
interface exists yet. The forms below are **placeholders, to be confirmed against `mg_evidence <command> --help` at
`<SCRIPTS>`** (`<final sha pending>`):

```
mg_evidence sha256 --repo <dir> --blob <rev>:<path>        # assumed: prints 64 lowercase hex of the blob bytes
mg_evidence sha256 --file <path>                           # assumed: prints 64 lowercase hex of the raw file bytes
mg_evidence lane-files --repo <dir> --rev <sha> --folder <folder> [--t-cut <T>]   # assumed: one line per request-record file
```

RT's PASS basis stays RT's own git commands in this pack (a checker does not verify a tool with the same tool). Where
the commands exist at `<SCRIPTS>`, RT may run them as a second, independent-of-RT cross-check and records "equal" or
"differs" beside its own value. A difference is a FAIL of the check it belongs to.

Script hashes in this pack are written `<final sha pending>`: the blobs at `run/study400-prep` tip `a858e8716`
(2026-12-10 23:32:57 EST) are not the values RT checks; RT checks the blobs at `<SCRIPTS>`.

### 0.7 Text lists used by several checks

Save these three files in `$W` before 4a (Git Bash heredocs; each line is one fixed string).

`$W/fields.txt`, the 23 lock-block field names of design §23a (lines 818-840 of the pre-lock blob):

```
cat > "$W/fields.txt" <<'EOF'
manifest roots
T_cut
manifest-script hash
extraction-script hash
grammar hash
dev seed commitment hash
model id
statistics reviewer session id
statistics review file hash
custodian session id
q9-rule hash
q9-cases hash
q10-rule hash
q10-cases hash
q11-rule hash
q11-cases hash
OS-5 owner words
OS-6 owner words
OS-7 owner words
OS-8 owner words
OS-9 owner words
owner-words record (path and commit)
H1 timestamp (EST)
EOF
```

`$W/needles.txt`, the §25 literal-count strings counted case-sensitively (banned words, ZM money figures, b141-1,
b141-4, b145-A3, b158-r1, F16, b158-N4, F8, Guards "realized", Endpoint, Arm fairness and Notes strings, GM, ⟨LOCK⟩):

```
cat > "$W/needles.txt" <<'EOF'
rarely
routinely
severe
pending
1,550,000
25,200,000
37,600,000
40,400,000
36,000,000
48,000,000
52,000,000
1,500,000
120 unreachable
1,102,941
16U_dev
2sU_dev
s = 8
past T_b halts
billing pause
(v6.4:
v6.3's
second pilot only
freeze record
disclosed-context note
realized
McNemar 1947
Fagerland
b98 part 2 §3
study's own lemma
Horowitz and Manski
0.164
q9-rule-v2
q9-cases-v2
more than 16
a change after H1 is a new design
no owner words
(OS-7, §23a)
x 4/3
<= 9 per window
N-exhausted
assigned-policy-failure
both arms at p
0.47-0.50
(360,000,000 - X - D)/200
§25 preamble
settled B_ue plus w_ue of every unsettled
No dispatch happens while any billed check is open
g_max = 1 + X/max(20U, 2sU_dev, 16U_pilot, V)
⟨LOCK⟩
EOF
```

`$W/needles-i.txt`, the strings counted ignoring case (banned words again, b158-N7, F15):

```
cat > "$W/needles-i.txt" <<'EOF'
rarely
routinely
severe
pending
draft
not sealed
started
EOF
```

Scanned part (design §25): the H1 bytes minus §25 itself, i.e. lines 1 to the line before `## Appendix Z (not hashed)`,
leaving out the lines from `## 25. Non-writer PASS packets` up to the line before `## 26. Glossary`:

```
scanned() {  # $1 = blob spec; prints the scanned part
  t=$(mktemp); git cat-file blob "$1" > "$t"
  z=$(grep -n -F -x '## Appendix Z (not hashed)' "$t" | cut -d: -f1)
  a=$(awk 'index($0,"## 25. Non-writer PASS packets")==1 {print NR}' "$t")
  b=$(awk 'index($0,"## 26. Glossary")==1 {print NR}' "$t")
  head -n $((a-1)) "$t"; sed -n "${b},$((z-1))p" "$t"; rm -f "$t"
}
counts() {  # $1 = file; prints "<count><TAB><needle>" for every needle, then the 16U_dev line rule
  while IFS= read -r x; do printf '%s\t%s\n' "$(grep -o -F -- "$x" "$1" | wc -l)" "$x"; done < "$W/needles.txt"
  while IFS= read -r x; do printf '%s\t-i %s\n' "$(grep -o -i -F -- "$x" "$1" | wc -l)" "$x"; done < "$W/needles-i.txt"
  printf '%s\t%s\n' "$(awk 'index($0,"16U_dev")>0 && index($0,"2sU_dev")==0 && index($0,"s = 8")==0 {c++} END {print c+0}' "$1")" "lines with 16U_dev and neither 2sU_dev nor s = 8"
}
```

Baseline on the pre-lock blob (recomputed for this pack): the scanned part has 991 lines; every count is 0 except
`1,500,000` 1, `1,102,941` 3, `16U_dev` 5, `2sU_dev` 11, `s = 8` 10, `billing pause` 8, `disclosed-context note` 1,
`realized` 10, `McNemar 1947` 2, `Fagerland` 2, `b98 part 2 §3` 1, `study's own lemma` 1, `Horowitz and Manski` 1,
`0.164` 1, `more than 16` 1, `a change after H1 is a new design` 1, `no owner words` 1, `(OS-7, §23a)` 1,
`N-exhausted` 2, `assigned-policy-failure` 1, `both arms at p` 1, `0.47-0.50` 1, `(360,000,000 - X - D)/200` 1,
`§25 preamble` 1, `settled B_ue …` 1, `No dispatch happens …` 1, `g_max = …` 1, `⟨LOCK⟩` 42, `-i draft` 23,
`-i started` 11; the 16U_dev line rule 0. RT recomputes the baseline itself in 7c; these numbers are a control only.

## 1. Runbook step 4 (before H1)

### 4a. Roots completeness → `$H/rt-roots-completeness.md`

**Inputs:** `$H/pm-lane-list.md` (committed), the 7A per-lane key mapping (CLAUDE.md "Paid key switching", owner
2026-12-10 14:58 EST: frozen ring key 3 then key 5; P1 key 4; O, P5 and P2 key 5), the committed roots record
`$ROOTS_COMMIT:$H/el-roots-record.txt`, `$PIN`, `$TCUT`.

**A. Lane folder list.** RT copies, by hand, every folder named in `pm-lane-list.md` into `$W/folders.txt`, one per
line, and writes in the record a table lane → folders → key from the 7A mapping. Every lane of the 7A mapping must
appear in `pm-lane-list.md` (the reading of "each key's lane log" is the PM's extract, minor 8; RT states it).

**B. Names per lane folder at `$PIN` (names only, no content).**

```
while IFS= read -r d; do git -C "$OUT" ls-tree -r --name-only "$PIN" -- "$d"; done < "$W/folders.txt" > "$W/names.txt"
grep -c -F holdout "$W/names.txt"                                   # must print 0; if not, stop and do not open the list
awk -F/ '{n=$NF} n=="wire.jsonl" || (index(n,"wire-")==1 && substr(n,length(n)-5)==".jsonl")' "$W/names.txt" > "$W/req.txt"
awk -F/ '{n=$NF} index(n,".jsonl")>0 && !(n=="wire.jsonl" || (index(n,"wire-")==1 && substr(n,length(n)-5)==".jsonl"))' "$W/names.txt" > "$W/other-jsonl.txt"
wc -l < "$W/req.txt"; wc -l < "$W/other-jsonl.txt"
```

`names.txt` is attached to the record (item 3). Every line of `other-jsonl.txt`, and any other name that could be a
provider request log, gets a statement "not a provider request log" with the reason, or a flag.

**C. First-add committer time of each request-record file, at `$PIN`.**

```
while IFS= read -r p; do printf '%s\t%s\n' "$(git -C "$OUT" log "$PIN" --diff-filter=A --format=%ct -- "$p" | tail -n 1)" "$p"; done < "$W/req.txt" > "$W/times.txt"
tc=$(date -d "$TCUT" +%s); echo "T_cut epoch $tc"
awk -F'\t' -v tc="$tc" '$1=="" {print "NOADD\t" $2; next} $1+0 < tc+0 {print "IN\t" $2; next} {print "LATE\t" $2}' "$W/times.txt" > "$W/split.txt"
awk -F'\t' '$1=="IN" {print $2}' "$W/split.txt" > "$W/in.txt"
cut -f1 "$W/split.txt" | sort | uniq -c                               # counts of IN, LATE, NOADD
```

`git log` lists newest first, so `tail -n 1` is the oldest add (the file-time source "committer time of the first
commit that added the path", runbook 3b, N-c).

**D. Class lines and roots of the record.**

```
rr=$(mktemp); git cat-file blob "$ROOTS_COMMIT:$H/el-roots-record.txt" > "$rr"
awk 'NR==1 {next} $0=="" {exit} index($0,"(")==1 {print}' "$rr" > "$W/classlines.txt"
awk '{ s=$0; k=0; i=index(s,": "); while (i>0) {k+=i+1; i=index(substr(s,k+1),": ")}
       cls=substr(s,1,3); name=substr(s,5,k-6); n=split(substr(s,k+1),a,"; ");
       for (j=1;j<=n;j++) print cls "\t" name "\t" a[j] }' "$W/classlines.txt" > "$W/roots.tsv"
cut -c1-3 "$W/classlines.txt" | LC_ALL=C sort -c && echo "classes in order"
cut -c1-3 "$W/classlines.txt" | sort -u | tr '\n' ' '; echo        # (a) (b) (c) (d)
awk -F'\t' '$3!="none" {print $3}' "$W/roots.tsv" | sort | uniq -d | wc -l                 # DOUBLE ROOT: 0
awk -F'\t' 'NR==FNR {d[++n]=$0; next} $3!="none" {ok=0; for (i=1;i<=n;i++) if ($3==d[i] || index($3, d[i] "/")==1) ok=1; if (!ok) print $3}' "$W/folders.txt" "$W/roots.tsv"   # roots outside the lane list: no output
```

(The class line format is the script's: `(<class>) <name>: <folder>; <folder>; ...`, split at the last `": "`.)

**E. The three counts.**

```
# O = request-record files with first-add < T_cut that are not under exactly one root
awk -F'\t' 'NR==FNR {if ($3!="none") r[++n]=$3; next} {ok=0; for (i=1;i<=n;i++) if (index($0, r[i] "/")==1) ok++; if (ok!=1) print ok "\t" $0}' "$W/roots.tsv" "$W/in.txt" > "$W/outside-root.txt"
wc -l < "$W/outside-root.txt"                                          # O: 0
# per lane folder: IN file count and the classes whose roots lie in it
while IFS= read -r d; do
  printf '%s\t%s\t%s\n' "$d" "$(awk -v d="$d" 'index($0, d "/")==1' "$W/in.txt" | wc -l)" \
    "$(awk -F'\t' -v d="$d" '$3!="none" && ($3==d || index($3, d "/")==1) {print $1}' "$W/roots.tsv" | sort -u | tr '\n' ' ')"
done < "$W/folders.txt" > "$W/folder-classes.txt"
cat "$W/folder-classes.txt"
```

- **U (lanes with no class)** = lanes of `pm-lane-list.md` with at least one IN file and an empty class field in
  `folder-classes.txt` for all their folders, plus lanes that hold no IN file and appear in no class line at all (a
  fixed-class lane must still appear, with root `none`; a ring lane with no file needs no line). RT writes the
  lane-by-lane table and the count. PASS needs 0.
- **D (lanes with more than one class)** = lanes whose folders show more than one class in `folder-classes.txt`, plus
  the DOUBLE ROOT count of D. A lane split only because §141 moved its frozen-binary runs into (a) is not counted when
  every such run has a `flag: lane name <X>, frozen binary: <run>` line; RT states this reading (§140-§141: the class is
  decided per run by its recorded binary). If research disagrees with this reading, research rules before H1. PASS needs 0.
- **O (files outside their class's root)** = lines of `outside-root.txt`. PASS needs 0.

**F. Basis, late files, problems, counts agree.**

```
grep -c -F "Basis: T_cut $TCUT;" "$rr"                                                   # 1
grep -c -F "at pinned commit $PIN;" "$rr"                                                 # 1
grep -c -F "file time = committer time of the first commit that added the path" "$rr"     # 1
head -n 1 "$rr"                                       # begins "Writer: EL"; does not contain " INVALID"
grep -c -F 'problem: ' "$rr"                                                              # 0
grep -c -F 'NOADD' "$W/split.txt"                                                         # 0
awk -F'\t' '$1=="LATE" {print $2}' "$W/split.txt" > "$W/late.txt"; wc -l < "$W/late.txt"  # 0 (late files)
while IFS= read -r p; do grep -c -F -e "flag: LATE $p" -e "flag: COMMITTED AFTER T_cut, listed and not counted: $p" "$rr"; done < "$W/late.txt"   # each 1, if any
grep -F 'Basis: T_cut' "$rr"                          # "counted <N> in <M> run folders, at or after T_cut 0."
wc -l < "$W/in.txt"                                    # must equal <N>
```

Late files: the runbook wants each late file listed in a `flag: LATE <path> (first added <time>)` line; the script at
`run/study400-prep` tip `a858e8716` writes `flag: COMMITTED AFTER T_cut, listed and not counted: <path> (first added
<time>)` instead. RT accepts either wording as "flagged" and records which one `<SCRIPTS>` writes. Any late file at all
is a stop for step 3 (runbook 3d: back to step 2a), so the PASS value is 0, and every file RT finds late must also be
flagged in the record by path (a late file RT finds that the record does not flag is a FAIL).

**G. Outside list (item 4).**

```
git -C "$OUT" log -1 --format=%cI "$PIN" -- x38                                    # before 2026-12-09T16:05:58-05:00
fz=$(date -d 2026-12-09T16:05:58-05:00 +%s)
for d in evidence/MG-286 evidence/MG-375 evidence/MG-642; do
  echo "== $d newest commit $(git -C "$OUT" log -1 --format=%cI "$PIN" -- "$d")"
  grep -F -e "  outside: $d" -e "OUTSIDE ENTRY NOT SHOWN BEFORE THE FREEZE: $d" "$rr"
  awk -F'\t' -v d="$d" 'index($3, d "/")==1 || $3==d {print "in class " $1 ": " $3}' "$W/roots.tsv"
done
```

For each `outside:` note RT converts the printed `newest` time with `date -d "<time>" +%s` and checks it is less than
`$fz`. PASS for each MG run: either an `outside:` note whose newest record time is before the freeze instant, or the
`OUTSIDE ENTRY NOT SHOWN BEFORE THE FREEZE` flag **and** the run in a (d) class line. A newest commit date after the
freeze beside a note showing earlier records is consistent ("records committed later"); RT states it. A run with
neither a note nor a (d) line is a FAIL. x38 PASS: newest commit date before the freeze instant.

**H. Flags (item 5).** `grep -n -F 'flag: ' "$rr"` lists every flag line. RT writes one disposition per line:
`BINARY NOT RECORDED` / `KEY NOT RECORDED` accepted under §139 when the line lists the files searched; `lane name <X>,
frozen binary` accepted under §141; `OUTSIDE ENTRY NOT SHOWN BEFORE THE FREEZE` accepted under §144 when the run is in
(d); `UNLISTED LANE` or a late-file flag = FAIL (stop, back to EL / step 2a).

**PASS iff** U = 0, D = 0, O = 0, late 0, NOADD 0, problems 0; classes (a)-(d) all present and in order; root `none`
only where that lane's IN count in `folder-classes.txt` is 0; no root outside the lane list; IN count = the record's
counted N; basis T_cut, PIN and file-time source equal to EL's; every flag disposed; every outside run shown before the
freeze or in (d); every non-`wire*.jsonl` name explained. **FAIL:** any of these not met; goes back to EL (runbook 4,
"Stop").

**Record line:**
`4a | PASS | <time> EST | RT | lanes <k>; unclassed 0; double 0; outside-root 0; late 0 (flag wording: <LATE or COMMITTED AFTER T_cut>); no-first-add 0; IN files <N> = roots basis <N>; classes (a)-(d) in order; roots record <ROOTS_COMMIT> blob sha256 <hex>; PIN <pin>; T_cut <t>; file time = first-add committer time at PIN; outside: x38 <date>, MG-286 <note/d>, MG-375 <note/d>, MG-642 <note/d>; flags <f>, all disposed; reading of "each key's lane log" = PM's extract`

### 4b. Manifest → `$H/rt-manifest-script-check.md`

**Inputs:** `$MANIFEST_COMMIT:$H/manifest-pre-h1.txt`, the 4a files `in.txt` and `roots.tsv` (4a must be PASS first),
`$PIN`, `$TCUT`, `$SCRIPTS:$S/manifest.py`.

```
m=$(mktemp); git cat-file blob "$MANIFEST_COMMIT:$H/manifest-pre-h1.txt" > "$m"
# RT's own rows, from its own listing: sha256 of the blob at PIN, first-add time in UTC, path; sorted by path
while IFS= read -r p; do
  sha=$(git -C "$OUT" cat-file blob "$PIN:$p" | sha256sum | cut -c1-64)
  ct=$(git -C "$OUT" log "$PIN" --diff-filter=A --format=%ct -- "$p" | tail -n 1)
  printf '%s\t%s  %s  %s\n' "$p" "$sha" "$(date -u -d "@$ct" +%Y-%m-%dT%H:%M:%SZ)" "$p"
done < "$W/in.txt" | LC_ALL=C sort -t "$(printf '\t')" -k1,1 | cut -f2- > "$W/rt-rows.txt"
tail -n +2 "$m" | awk 'index($0,"#")!=1' > "$W/man-rows.txt"
cmp "$W/rt-rows.txt" "$W/man-rows.txt" && echo ROWS-EQUAL
head -n 1 "$m"                                                              # no " INVALID"
grep -c -F -x "# T_cut: $TCUT" "$m"                                         # 1
grep -c -F "at pinned commit $PIN" "$m"                                     # 1
rs=$(git cat-file blob "$ROOTS_COMMIT:$H/el-roots-record.txt" | sha256sum | cut -c1-64)
grep -c -F "sha256 (git blob) $rs" "$m"                                     # 1
grep -F '# roots record: ' "$m"                                             # names $ROOTS_COMMIT:$H/el-roots-record.txt
grep -F '# listed: ' "$m"                     # "# listed: <N>; under the roots with file time at or after T_cut: 0; problems: 0"
grep -c -F '# committed after T_cut, not listed: ' "$m"                     # 0
ms=$(git cat-file blob "$SCRIPTS:$S/manifest.py" | sha256sum | cut -c1-64); echo "$ms"
grep -c -F -x "# manifest script sha256 (git blob): $ms" "$m"               # 1
grep -F 'manifest.py' "$R/$H/el-script-record.md"                           # the script record's sha256 equals $ms (read by eye)
git cat-file blob "$SCRIPTS:$S/manifest.py" | grep -n -F -e holdout -e MidiGenesis-out -e '"midi' -e '"rc1' -e '"evidence' -e '"reserve' -e '"x38'
```

The last command lists every place the script names a folder. At tip `a858e8716` it prints only the docstring rule 5
and two holdout-skip lines (the pathspec exclude and the `parts` test); RT reads the script at `<SCRIPTS>` and states
that it holds no hand-picked path or exclusion list other than the holdout name skip, recorded as the standing safety
rule (minor 5).

**PASS iff** `ROWS-EQUAL` (path, sha256 and time); header T_cut, pin and roots blob sha256 equal; late count 0 and no
late line; problems 0 and no INVALID; script blob sha256 equals the header and the script record; no hand-picked list.
**FAIL:** any difference (a planted skipped or extra file shows as a `cmp` difference: `diff "$W/rt-rows.txt"
"$W/man-rows.txt"` names it).

**Record line:**
`4b | PASS | <time> EST | RT | manifest <MANIFEST_COMMIT> blob sha256 <hex>; rows <N> equal to RT's own listing (path, sha256, time); header T_cut <t>, PIN <pin>, roots blob sha256 <hex>; late 0; problems 0; manifest.py blob sha256 <final sha pending> = header = script record; holdout name skip only (standing safety rule)`

### 4c. Grammar → `$H/rt-grammar-check-h1.md`

```
g=docs/lab/research-review-audit/agents-1210b/h1-staging
git rev-parse "HEAD:$g/grammar-v3.md"                                  # df56416bf5e74da89c139774f736e0f7cc2a4300
git cat-file blob "HEAD:$g/grammar-v3.md" | sha256sum | cut -c1-64     # 6ae567c4efb322a88501e477e8ad2abf241af090e38b4fba807fdd59ad0feafb
git rev-parse "HEAD:$g/f16-table-v2.md"                                # 2ea9a5bc82a1a1e1a21ada596f401d9ded508bac
git cat-file blob "HEAD:$g/f16-table-v2.md" | sha256sum | cut -c1-64   # 749355c4c15761bdc2ef7699451767ada394848c43f6948e1cbcad5fc0b05a35
git cat-file -e "9b52cb69d:$g/rt-grammar-check.md" && echo "PASS record present at 9b52cb69d"
C=<candidate SHA named by the PM>
for f in include/midigenesis/core/score.h src/core/score.cpp src/core/validate.cpp src/generators/song.cpp \
         src/theory/voice_counterpoint_instruments.cpp include/midigenesis/theory/theory.h \
         src/generators/rhythm_arrangement.cpp src/generators/catalog.cpp src/mgl/lint.cpp; do
  printf '%s %s\n' "$(git rev-parse "$C:$f")" "$f"
done
```

Expected blob ids (f16-table-v2 §0, at `879ba14de`): score.h `6810d3d5…`, score.cpp `0cbd5c82…`, validate.cpp
`481b85fa…`, song.cpp `ec768581…`, voice_counterpoint_instruments.cpp `502351e1…`, theory.h `b038bfee…`,
rhythm_arrangement.cpp `8dd0d7e7…`, catalog.cpp `6a9d6a85…`, lint.cpp `55c4611c…` (full ids in the table). **PASS
iff** both subject blobs and sha256 values equal P6; the existing PASS record is at `9b52cb69d`; the nine blob ids at
the candidate SHA equal the table's; O-1..O-3 closed or accepted and O-4 noted under §136. **FAIL:** a subject byte
change (then a new full §138 C4 two-list check), or a cited source blob that differs at the candidate SHA (the cited
line is re-read; a changed value reopens the F16 table). FAIL goes to research.

**Record line:**
`4c | PASS | <time> EST | RT | grammar-v3 blob df56416b… sha256 6ae567c4…; f16-table-v2 blob 2ea9a5bc… sha256 749355c4…; cites PASS rt-grammar-check.md at 9b52cb69d; nine source blobs equal at candidate <C>; O-1..O-3 closed/accepted; O-4 noted (§136)`

### 4d. Extraction source → `$H/rt-extraction-source-check.md`

**Input:** the extraction script blob at `<SCRIPTS>` only (RT does not run it).

```
x=$(mktemp); git cat-file blob "$SCRIPTS:$S/extract_profile.py" > "$x"
git cat-file blob "$SCRIPTS:$S/extract_profile.py" | sha256sum | cut -c1-64             # <final sha pending>; = script record row
# (1)(2) every record field the script reads, by name, with the number of reading places
awk '{s=$0; while ((i=index(s,"line.get(\""))>0) {s=substr(s,i+10); print substr(s,1,index(s,"\"")-1)};
      s=$0; while ((i=index(s,"line[\""))>0) {s=substr(s,i+6); print substr(s,1,index(s,"\"")-1)}}' "$x" | sort | uniq -c
grep -n -F -e 'line.get(' -e 'line["' -e 'json.loads' -e 'open(' "$x"                   # every reading place, with line numbers
grep -c -F -e '"status"' -e '"lane"' -e '"arm"' -e '"Q"' -e '"brief"' -e '"outcome"' "$x"   # 0
# (4) published values: the profile block
awk 'index($0,"profile = {")>0 {p=1} p {print NR": "$0} index($0,"json.dump(profile")>0 {p=0}' "$x"
# latency allow-list and exclusions
grep -n -F -e 'LATENCY_BUILDS = (' -e 'LATENCY_EXCLUDED_KINDS = (' -e 'LATENCY_SOURCE = (' "$x"
grep -n -F 'LATENCY_BUILDS' "$x"                                                        # every use
git cat-file blob "$SCRIPTS:$S/rc1_lanes.json" | grep -n -F -e '"build_commit"' -e '"frozen_build_commit"'
# (3) time cut; (6) manifest read as a blob
grep -n -F -e 'tzinfo' -e 't_cut' -e 'cat-file' -e '--manifest-repo' -e 'stamp > t_cut' "$x"
```

Expected field set (4d item 1), each used only as stated: `event`, `id`, `model` (selection only); `utc` (time cut
only); `failed_before_sending`, `failure_kind` (latency exclusion only, on result rows, never published); `effort`,
`output_tokens`, `wall_ms` (values; `wall_ms` only of `event:"result"` rows, as `latency_ms`). At tip `a858e8716` the
`uniq -c` output is exactly these nine names (effort 2, event 2, failed_before_sending 2, failure_kind 2, id 2, model
1, output_tokens 2, utc 1, wall_ms 2); RT re-derives it at `<SCRIPTS>`. Any tenth name, or any of the nine used
otherwise (for example `failure_kind` removing a request from n, or `id` printed), is a FAIL. The script also reads the
committed roots record named in the manifest header (`read_builds`: run folder → build commit, sha256-checked); RT
records that read as a research-repository record, not RC1 content.

**Latency allow-list = exactly the four builds.** `grep -n -F 'LATENCY_BUILDS = ('` must print exactly one line, and
that line must be exactly `LATENCY_BUILDS = ("3190b5597", "65bcd68d7", "0a05f7f21", "8555d5e46")`: four entries,
these four, no other (note 001; rulings §146; RT step 4f record of 2026-12-10 23:30 EST, all four MAPPABLE). Every
`build_commit` / `frozen_build_commit` value in `rc1_lanes.json` must be one of the four, or RT lists the build whose
rows will be "absent" and counted per build (§146). Every use of `LATENCY_BUILDS` must be a membership test or a log
entry; a use that widens the list is a FAIL.

**§21 fields-read reading (RT writes it in the record, and the H1 record repeats it).** Published fields are §21's
only: n, p50/p90/p99 of `output_tokens` and `latency_ms` (or "absent"), the per-effort counts with "absent" counted,
the timeout-and-cancel count with the §145 labels, and the fallback only at n = 0. Selection (`event`, `id`, `model`),
time-cut (`utc`) and latency-exclusion (`failed_before_sending`, `failure_kind`) reads are read-only: none is
published, none enters a computed value, none removes a request from n (§144 O-R1, §145). They are therefore not
"fields read" in §21's sense, and "0 status, Q, lane or arm fields read" holds.

**Items 3-7 at `<SCRIPTS>`.** RT shows with line numbers: (3) lines after T_cut left out; a line with no readable
`utc` cuts the rest of its file; a `utc` without a UTC offset is unreadable (no crash); `--t-cut` must equal the
manifest header's T_cut (exit 2 otherwise); (4) the §145 labels at r > 1% (p99) and r > 10% (p90) with
r = timeouts and cancels / (latency rows + timeouts and cancels), the §146 denominator; null `effort` counted as
"absent"; (5) the log holds the script blob sha256, manifest blob sha256, model, fields read, T_cut, lines left out,
files affected, the latency mapping with source and definition, and `pin`; (6) the manifest is read as `REV:PATH` with
`git cat-file blob` (`--manifest-repo`); (7) the latency source names every build of the allow-list. For orientation
only: at tip `a858e8716` each of these appears in the code (`line_time`, `--t-cut` check, `"absent" if
line.get("effort") is None`, `"pin": rev`, `--manifest-repo`, `source_by_build`); RT confirms at `<SCRIPTS>`.

**PASS iff** 4d items 1-7 hold. **FAIL:** any extra field, any selector or exclusion field published or computed
with, a filter on n by status or `failure_kind`, the timeout count missing, the allow-list not exactly the four builds,
the manifest read from a working file without the P8 line. FAIL goes back to EL.

**Record line:**
`4d | PASS | <time> EST | RT | extract_profile.py blob sha256 <final sha pending>; fields read = event, id, model (selection), utc (time cut), failed_before_sending, failure_kind (latency exclusion), effort, output_tokens, wall_ms->latency_ms (result rows); 0 status/Q/lane/arm/brief/outcome names; published = n, p50/p90/p99 output_tokens and latency_ms, effort counts with absent, timeout-and-cancel count with §145 labels (denominator per §146), fallback at n = 0 only; latency allow-list = 3190b5597, 65bcd68d7, 0a05f7f21, 8555d5e46 exactly; per-line utc cut, no-offset = unreadable, --t-cut = header; manifest read as blob; log holds pin; §21 reading stated`

### 4e. Script blobs and eol → in `$H/rt-manifest-script-check.md`

RT's own scratch clone with `core.autocrlf=true` (the hardest case), at `<SCRIPTS>`:

```
c="$W/clone"; git clone -q --no-checkout "$R" "$c"; git -C "$c" config core.autocrlf true
git -C "$c" checkout -q --detach "$SCRIPTS"
git -C "$c" ls-files --eol -- "$S/" > "$W/eol.txt"; cat "$W/eol.txt"
awk 'index($0,"i/lf")!=1 || index($0,"w/lf")==0 || index($0,"attr/text eol=lf")==0' "$W/eol.txt" | wc -l     # 0
for f in manifest.py extract_profile.py roots_record.py models_page.py rc1_lanes.json fixture_test.py; do
  printf '%s %s %s\n' "$(sha256sum "$c/$S/$f" | cut -c1-64)" "$(git -C "$c" cat-file blob "$SCRIPTS:$S/$f" | sha256sum | cut -c1-64)" "$f"
done                                                                       # two equal columns per file
git -C "$c" show "$SCRIPTS:.gitattributes" | grep -c -F -x -e 'scripts/experiments/study400/** text eol=lf' -e 'docs/lab/research-review-audit/agents-1210b/h1-record/** text eol=lf'   # 2
git -C C:/GIT/MidiGenesis/.claude/worktrees/study400-run status --porcelain   # EL's run worktree: no output
```

**PASS iff** every script line shows `i/lf`, `w/lf` and `attr/text eol=lf`; each working-file sha256 equals its blob
sha256; both `.gitattributes` lines present; the run worktree is clean; each blob sha256 equals the script record.
**FAIL:** any CRLF, missing attribute, or sha256 difference. (At tip `a858e8716` both attribute lines are present,
lines 188-189.)

**Record line:**
`4e | PASS | <time> EST | RT | clone core.autocrlf=true at <SCRIPTS>; 6 files i/lf w/lf attr/text eol=lf; working sha256 = blob sha256 for each; .gitattributes study400 and h1-record lines present; run worktree clean; blob sha256 = script record (manifest <…>, extract <…>, roots <…>, models_page <…>, rc1_lanes <…>)`

### 4f. wall_ms source lines → `$H/rt-wall-ms-source-check.md`

RT checked this on 2026-12-10 23:30 EST (`h1-staging/rt-step-4f-wall_ms.md`, all four MAPPABLE). If `<SCRIPTS>`, the
binary-to-source table (3a item 4) and the trace blob are unchanged, the H1 record may cite it (R12); RT still runs the
blob and table checks below and records them.

```
tr=docs/lab/research-review-audit/agents-1210b/h1-staging/wall_ms-trace.md
git rev-parse "HEAD:$tr"                                                   # edaa92a5eeac87ef983439ce2a9ea4f98b534e10 (note 001)
git cat-file blob "HEAD:$tr" | sha256sum | cut -c1-64                       # 3c51e57bb962f1875bfe13c1e771c6121196b4258bc6f5bb4dc4bc7b4565d212
sha256sum C:/GIT/MidiGenesis-tmp/study400/wall_ms-trace.md | cut -c1-64    # equal to the line above
for c in 3190b5597 65bcd68d7 0a05f7f21 8555d5e46; do
  echo "== $c"
  git show "$c:tests/tools/real_validation.cpp" | grep -n -F -e 'inner_.send(req)' -e 'o["wall_ms"]' -e 'o["event"] = "result"' -e 'cc.stream = false' -e 'maxRateLimitRetries = 0' -e 'innerGuard'
  git show "$c:src/qt/claude.cpp" | grep -n -F 'guardedPostJson'
  git diff --stat 3190b5597 "$c" -- src/qt/llm.cpp src/qt/claude.cpp src/qt/provider_factory.cpp src/ai/budget.cpp src/ai/key_ring.cpp
done
```

RT then reads each hit in context (`git show "$c:<path>" | sed -n '<from>,<to>p'`) and confirms the four points of
runbook 4f. Expected positions (from the 4f record): 3190b5597 timer :472-474, write :517, stream :1296, retries
:1336, innerGuard :1343; 65bcd68d7 and 0a05f7f21 timer :564-566, write :609, stream :1430, retries :1470, innerGuard
:1477; 8555d5e46 timer :488-490, write :533, stream :1325, retries :1365, innerGuard :1372. Other `wall_ms` writes are
multi-request summaries (4f N3) and are not latency. The binary-to-source table of 3a item 4 must name a source commit
for every binary in the roots record's class lines; the source commits must be among these four for latency to map.

**PASS iff** the four points hold at every commit of the table, the trace blob is `edaa92a5…` and equals the
out-of-git copy, and the four commits equal `LATENCY_BUILDS` (4d). **Under §146** (later than the runbook): a build
that fails 4f, or a binary with "source not recorded", makes that build's rows "absent" and counted per build in the
extraction log; it is not a stop, provided the script does exactly that (4d). RT records which builds are mapped and
which are absent. This replaces runbook 4f's "no binary … has source not recorded" pass condition and its stop; RT
states the reading. **FAIL:** a point fails at a listed build that is still in `LATENCY_BUILDS` (the allow-list must
then drop it: back to EL), or the trace blob differs from the one RT checked.

**Record line:**
`4f | PASS | <time> EST | RT | trace blob edaa92a5… sha256 3c51e57b… = out-of-git copy; points 1-4 at 3190b5597, 65bcd68d7, 0a05f7f21, 8555d5e46 (path:line listed); binary-to-source table: <k> binaries, all mapped / <list> absent per §146; caveat N1 (credential read inside the timer) carried to the H1 record`

## 2. Runbook step 7 (on fill blob 6), step 8 re-check, and 9d

**Inputs:** fill blob 6 id and the ST fill blob id from `$H/h1-fill-worksheet.md`; every row source. RT reads fill
blobs by id (`git cat-file blob <id>`); nothing is staged.

### 7a. Lock-fill check → `$H/rt-h1-recompute.md` part 1

```
FB6=<fill blob 6 id from the worksheet>
L=$(git cat-file blob "$ROOTS_COMMIT:$H/el-roots-record.txt" | wc -l); echo "L $L"    # equals the script record's L
lockfill "$FB6"
git cat-file blob "$ROOTS_COMMIT:$H/el-roots-record.txt" | sha256sum | cut -c1-64      # roots blob sha256, for (3)
```

**Expected on fill blob 6:** `CR 0`; `AppZ 1`; `pa 818 pb 840`; `sa 818` and `sb = 840 + L - 1`; (1) two equal hashes;
(2) two equal hashes; (3) = the roots blob sha256; (4) `22 22`; (5) 20; (6) 0; (7) 2; (8) sum 22. **FAIL:** any
other value (back to step 6 for the value concerned).

**Lock-block byte copy (row 1, §144 O-R3).** Output (3) is the byte check: the `L` lines starting at the field line,
minus the 16 bytes `manifest roots: `, hash to the committed roots-record blob sha256. Beside the copy, the H1 record
states the roots record's path, commit, blob id, blob sha256 and `L` (runbook 9e); RT checks those five values against
`git rev-parse "$ROOTS_COMMIT:$H/el-roots-record.txt"`, the hash above and `wc -l`.

**Record line:**
`7a | PASS | <time> EST | RT | fill blob 6 <id>; CR 0; AppZ 1; (1) equal; (2) equal; (3) <hex> = roots blob sha256 (L <L>); (4) 22/22; (5) 20; (6) 0; (7) 2; (8) 22`

### 7b. Values (22 of 22) and copy-safety of the roots record

Field reader (prints the value after `<name>: `; each must print exactly one line):

```
field() { git cat-file blob "$1" | awk -v k="$2: " 'index($0,k)==1 {print substr($0,length(k)+1)}'; }
for n in "T_cut" "manifest-script hash" "extraction-script hash" "grammar hash" "model id" "statistics reviewer session id" \
         "statistics review file hash" "custodian session id" "q9-rule hash" "q9-cases hash" "q10-rule hash" "q10-cases hash" \
         "q11-rule hash" "q11-cases hash" "owner-words record (path and commit)"; do
  printf '%s | %s\n' "$n" "$(field "$FB6" "$n")"; done
```

Recompute each value from its source and compare (`=` means string-equal):

| Row | RT's command | Equal to |
|---|---|---|
| 1 | 7a (3) | roots blob sha256 |
| 2 | `cat "$R/$H/t-cut-note.md"`; `grep -F 'Basis: T_cut' "$rr"`; `grep -F '# T_cut: ' "$m"` | the same string in all three and in the field; `date -d` of it < H1 timestamp (checked in 9d) |
| 3 | `git cat-file blob "$SCRIPTS:$S/manifest.py" \| sha256sum \| cut -c1-64` | field; script record; manifest header |
| 4 | `git cat-file blob "$SCRIPTS:$S/extract_profile.py" \| sha256sum \| cut -c1-64` | field; script record |
| 5 | `git cat-file blob "HEAD:docs/lab/research-review-audit/agents-1210b/h1-staging/grammar-v3.md" \| sha256sum \| cut -c1-64` | field; `6ae567c4…` |
| 7, 8 | `sha256sum "<saved page>" \| cut -c1-64` (Git Bash), or **PowerShell** `Get-FileHash -Algorithm SHA256 '<saved page>'` on the file itself; RT opens the saved page and finds the newest Opus id | the `model id` field line holds `<id> (models-overview page hash and EST time: sha256 <hex>, read <YYYY-MM-DD HH:MM:SS> EST)` equal to `el-model-id-read.md` |
| 9, 11 | `grep -F -e 'statistics' -e 'custodian' "$R/$H/pm-session-starts.md"` and the first line `Session id: <id>` of ST's and CU's first files | field = both sources |
| 10 | `git cat-file blob <ST fill blob id> \| sha256sum \| cut -c1-64` | field |
| 12-17 | `for f in q9-rule-v3 q9-cases-v3 q10-rule-v2 q10-cases-v2 q11-rule-v2 q11-cases-v2; do git cat-file blob "HEAD:docs/lab/research-review-audit/agents-1210b/q9-q11/$f.md" \| sha256sum \| cut -c1-64; done` | fields, in order; controls `473dfbe7…`, `c0aea65e…`, `01ad3410…`, `fdf8cb3a…`, `e11ad88b…`, `3d8f29c9…` (recomputed for this pack) |
| 18-22 | `for k in 5 6 7 8 9; do diff <(field "$FB6" "OS-$k owner words") <(git cat-file blob 0da9bbdac93c5c72815257733042b18239bcd638:docs/lab/research-review-audit/agents-1210b/b136-h1-literals.md \| awk -v k="OS-$k =" 'index($0,k)==1') && echo "OS-$k equal"; done` | five `equal` lines (b136 lines 69-73) |
| 23 | `field "$FB6" "owner-words record (path and commit)"` | `docs/lab/research-review-audit/agents-1210b/b136-h1-literals.md at 0da9bbdac93c5c72815257733042b18239bcd638` |

Rows 6 and 24 are still `⟨LOCK⟩` in fill blob 6 (checked by 7a (7) = 2).

**RT's own copy-safety check of the roots record (runbook 3c items 1-4, repeated with RT's commands).**

```
v=$(mktemp); git cat-file blob "$ROOTS_COMMIT:$H/el-roots-record.txt" > "$v"
tr -cd '\r' < "$v" | wc -c                                            # 0
iconv -f UTF-8 -t UTF-8 "$v" > /dev/null && echo "valid UTF-8"
tail -c 1 "$v" | od -An -c; tail -c 2 "$v" | head -c 1 | od -An -c   # "\n", then not "\n"
awk 'index($0,"```")==1' "$v" | wc -l                                  # 0
grep -c -F -x '## Appendix Z (not hashed)' "$v"                       # 0
grep -o -F '⟨LOCK⟩' "$v" | wc -l                                       # 0
while IFS= read -r k; do awk -v k="$k: " 'index($0,k)==1' "$v"; done < "$W/fields.txt" | wc -l   # 0
counts "$v" | awk -F'\t' '$1!="0"'                                     # no output (every needle 0, case-sensitive and -i)
```

**PASS iff** 22 of 22 equal, the ST fill blob sha256 equals row 10, and all copy-safety outputs as shown. **FAIL:** any
difference (back to step 6), or a copy-safety failure (back to EL, runbook 3c). Note for research: the -i needles
(`draft`, `started`, `pending`, `realized`, `s = 8`) are common words; if a lane folder name contains one, 3c item 4
cannot pass by a wording change, because folder names are fixed. RT reports such a case as a FAIL with the path; it
needs a research ruling, not a script change.

**Record line:**
`7b | PASS | <time> EST | RT | 22/22 values equal their sources (rows 1-5, 7-23); ST fill blob <id> sha256 <hex> = row 10; model id <id> on saved page sha256 <hex>; roots record copy-safety: CR 0, UTF-8, final LF single, 0 fence lines, 0 Appendix Z, 0 ⟨LOCK⟩, 0 field-name lines, 0 needles`

### 7c. §25 literal counts not disturbed

```
scanned "$PRELOCK:$F" > "$W/scan-pre.txt"; scanned "$FB6" > "$W/scan-fb6.txt"
counts "$W/scan-pre.txt" > "$W/c-pre.txt"; counts "$W/scan-fb6.txt" > "$W/c-fb6.txt"
paste "$W/c-pre.txt" "$W/c-fb6.txt" | awk -F'\t' '$1!=$3 {print "CHANGED " $2 ": " $1 " -> " $3}'
```

**Expected:** exactly one line, `CHANGED ⟨LOCK⟩: 42 -> 20` (fill blob 6 fills 22 placeholders; on fill blob 8 the line
reads `-> 19`, on the H1 blob `-> 18`). Every other count equal, and the baseline equal to the values in 0.7.
**FAIL:** any other changed count. Runbook 7c makes it a stop (roots record → back to EL, 3c item 4; owner words or
model id → PM reports to the owner). Ruling §146 adds that a count changed only by the roots-record text is recorded as
caused by the copy, not as a design change; this pack keeps the runbook's stop as the conservative default and records
the §146 cause beside it, unless research rules otherwise before step 7. A count that breaks a §25 pass condition (a
banned word, `freeze record`, `second pilot only`, `(v6.4:`, `v6.3's`, a ZM figure, `x 4/3`) is a FAIL in every case.

**Record line:**
`7c | PASS | <time> EST | RT | scanned part pre-lock <lines> lines, fill blob 6 <lines> lines; <k> needles case-sensitive + 7 -i + 16U_dev line rule; all equal except ⟨LOCK⟩ 42 -> 20`

### Step 8 re-check on fill blob 8 (appended to the step 7 record)

```
FB8=<fill blob 8 id from the worksheet>
lockfill "$FB8"                                                     # as 7a except (5) 21 and (7) 1
a=$(mktemp); b=$(mktemp); git cat-file blob "$FB6" > "$a"; git cat-file blob "$FB8" > "$b"
awk 'NR==FNR {x[FNR]=$0; next} x[FNR]!=$0 {c++} END {print c+0}' "$a" "$b"     # 1
wc -l < "$a"; wc -l < "$b"                                                     # equal
field "$FB8" "dev seed commitment hash"                                        # = commitment in pm-seed-log-1.md
grep -c -F 'draw ' "$R/$H/pm-seed-log-1.md"                                    # 1 (one draw entry)
```

**PASS iff** lockfill as 7a except (5) 21 and (7) 1; one line pair differs; the field equals the seed log's 64-hex
commitment; the log has one draw, size 32 bytes, "copies equal: True". **Record line:**
`8-recheck | PASS | <time> EST | RT | fill blob 8 <id>; 7a as fill blob 6 except (5) 21, (7) 1; differs from fill blob 6 in 1 line pair; row 6 = pm-seed-log-1 commitment <hex>; 1 draw entry`

### 9d. RT recompute on the H1 commit (before any push)

```
H1C=<H1 commit id>
h1hash "$H1C:$F"                                                    # CR 0, AppZ 1, bytes <n>, H1 <hex>
lockfill "$(git rev-parse "$H1C:$F")"                               # (1)-(3) as 7a, (4) 22 22, (5) 22, (6) 0, (7) 0, (8) 22
git show --name-only --format= "$H1C"                               # exactly the design path and $H/st-review-and-dispositions.md
git rev-parse "$H1C:$F"                                             # = the index blob research hashed in 9a
git cat-file blob "$H1C:$H/st-review-and-dispositions.md" | sha256sum | cut -c1-64   # = row 10
for f in q9-rule-v3 q9-cases-v3 q10-rule-v2 q10-cases-v2 q11-rule-v2 q11-cases-v2; do git cat-file blob "$H1C:docs/lab/research-review-audit/agents-1210b/q9-q11/$f.md" | sha256sum | cut -c1-64; done   # = rows 12-17
ts=$(field "$H1C:$F" "H1 timestamp (EST)"); echo "$ts"
echo $(( $(git log -1 --format=%ct "$H1C") - $(date -d "$ts" +%s) ))   # between 0 and 900
echo $(( $(date -d "$ts" +%s) - $(date -d "$TCUT" +%s) ))            # greater than 0 (T_cut < H1 timestamp)
git branch -r --contains "$H1C"                                     # no output: not pushed
scanned "$H1C:$F" > "$W/scan-h1.txt"; counts "$W/scan-h1.txt" > "$W/c-h1.txt"
paste "$W/c-pre.txt" "$W/c-h1.txt" | awk -F'\t' '$1!=$3 {print "CHANGED " $2 ": " $1 " -> " $3}'   # only "⟨LOCK⟩: 42 -> 18"
```

RT also checks that the H1 log line research drafted is string-equal to
`H1 = sha256(git cat-file blob <H1C>:docs/lab/research-review-audit/agents-1210b/b105/part-1-design-v7.1.md, bytes [0, start of line "## Appendix Z (not hashed)")) = <hex>`
with `<hex>` = RT's `h1hash` value (the PM checks it against the §23a template too).

**PASS iff** CR 0, AppZ 1, RT's H1 hex equals research's; 7a as listed; exactly two paths in the commit; rows 10 and
12-17 equal on the commit's blobs; field 24 ≤ committer time ≤ field 24 + 15 minutes; T_cut < field 24; the commit is
on no remote branch; only the `⟨LOCK⟩` count changed. **FAIL:** any of these; the commit is not H1, is not pushed, and
research restores the placeholders (new pre-lock commit, checked by 0.5) and re-runs steps 6-9 (runbook 9 restart).

**Record line:**
`9d | PASS | <time> EST | RT | H1 commit <id> committer <time>; H1 = <hex>; bytes <n>; CR 0; AppZ 1; 7a (1)(2) equal, (3) <roots sha256>, (4) 22/22, (5) 22, (6) 0, (7) 0, (8) 22; commit paths 2; rows 10, 12-17 equal; field 24 <ts>, committer - field 24 = <s> s; T_cut < field 24; on no remote branch; §25 counts unchanged except ⟨LOCK⟩ 42 -> 18`

## 3. Dry runs R1-R13 (records in `$H/dry-run/`, before the owner's word)

Fixtures, scratch clones and the current pre-lock commit only. Nothing pushed. Each record names its shell.

| # | Commands (Git Bash unless named) | PASS (done looks like) | FAIL | Record and result line |
|---|---|---|---|---|
| R1 | 4a sections A-H with `OUT` = E4's fixture repository, `PIN` = its pin, `ROOTS_COMMIT` = the fixture record's commit; then once per planted fault (lane with no class, lane in two classes, file outside its root, file at exactly T_cut, a log named other than `wire*.jsonl`, an outside folder, MG folder with records before / after the freeze) | each fault found with the right count (U, D, O, LATE, `other-jsonl.txt`, outside note / (d) flag); a file at exactly T_cut lands in LATE (`$1+0 < tc` is false); x38 date listed; the "committed later" MG case stated as consistent; every flag disposed; the clean fixture gives all counts 0; the lane-log reading stated | a planted fault not found, or a count other than planted | `rt-r1-roots-fixture.md`; `R1 \| PASS \| <time> EST \| RT \| faults planted <k>, found <k>; clean fixture U 0 D 0 O 0 late 0` |
| R2 | 4b with `OUT` = E1's fixture, once clean and once each with one planted skipped file and one planted extra file in the manifest copy | clean: `ROWS-EQUAL`; planted: `cmp` differs and `diff` names exactly the planted path; header pin, T_cut, roots blob sha256 and late count compared; holdout skip recorded | a planted file not named, or a clean difference | `rt-r2-manifest-fixture.md`; `R2 \| PASS \| <time> EST \| RT \| clean equal; skipped and extra files each named` |
| R3 | `h1hash "$PRELOCK:$F"`; then `c=$(mktemp -d)/c; git clone -q "$R" "$c"; cd "$c"; git checkout -q --detach "$PRELOCK"; git add -- "$F"; h1hash ":$F"; h1hash "$(git hash-object -w --path="$F" "$F")"`; `cd "$R"` | all three print `CR 0`, `AppZ 1`, `bytes 135481`, `H1 66d1fc940532b7a9045b173ea8f155d199cbb349198bcf4a4fabf37e95508b08` | any other line | `rt-r3-h1-hash.md`; `R3 \| PASS \| <time> EST \| RT \| commit, index and hash-object blob all 0/1/135481/66d1fc94…` |
| R4 | In a scratch clone at `<PRELOCK>` with E4's fixture roots record committed there (never pushed): runbook step 6 commands with fake values (`v` = the fixture record blob) and `git hash-object -w --path`; `lockfill`; then a fake seed (fill 8) and a fake field 24 with `git add` + `lockfill ":$F"`-style blob (`git rev-parse :$F`); then planted faults: an extra change outside the block; roots records with a three-backtick line, a `⟨LOCK⟩`, a line starting `T_cut: `, a §25 needle; a working file saved with CRLF then `git hash-object -w --path` | fill 6: CR 0, AppZ 1, (1)(2) equal, (3) = fixture blob sha256, (4) 22/22, (5) 20, (6) 0, (7) 2, (8) 22; fill 8: (5) 21, (7) 1, 1 line pair differs; index: (5) 22, (7) 0, 1 line pair differs (`H1 timestamp (EST): `); the extra change makes (1) or (2) differ; each bad roots record caught by 7b copy-safety or 7c; the CRLF file gives an LF blob (`tr -cd '\r' \| wc -c` 0 on the blob) | any expected value missed | `rt-r4-lock-fill.md`; `R4 \| PASS \| <time> EST \| RT \| fill6/fill8/index counts as runbook; 5 planted faults caught; CRLF -> LF blob` |
| R5 | rows 12-17 loop of 7b at HEAD; `for k in 5 6 7 8 9; do git cat-file blob HEAD:docs/lab/research-review-audit/agents-1210b/b136-h1-literals.md \| awk -v k="OS-$k =" 'index($0,k)==1' \| wc -l; done`; `git log -1 --format=%H -- docs/lab/research-review-audit/agents-1210b/b136-h1-literals.md` | six hashes equal `473dfbe7…`, `c0aea65e…`, `01ad3410…`, `fdf8cb3a…`, `e11ad88b…`, `3d8f29c9…`; five `1`s; last commit `0da9bbdac93c5c72815257733042b18239bcd638` | a hash differs, an OS line not found once, or a later b136 commit (reported) | `rt-r5-rule-files.md`; `R5 \| PASS \| <time> EST \| RT \| six rule-file sha256 equal; OS-5..OS-9 once each; b136 last commit 0da9bbdac` |
| R6 | Git Bash: `z=$(mktemp); head -c 32 /dev/zero > "$z"; sha256sum "$z" \| cut -c1-64; xxd -p -c 64 "$z" \| tr -d '\n' \| sha256sum \| cut -c1-64; xxd -p -c 64 "$z" \| xxd -r -p \| sha256sum \| cut -c1-64`; a test log with two `draw 1 \|` lines: `grep -c -F 'draw ' <log>`. **PowerShell**, scratch folders only, the step 8 line with `[System.Security.Cryptography.RandomNumberGenerator]::Create().GetBytes($b); ` removed and paths `C:\MG-rt-test\h1\dev-seed-1.bin`, `C:\MG-rt-test-2\h1\dev-seed-1.bin`: run once with a folder missing, once with a folder inside a git repository, once valid | raw-byte and hex-decoded hashes `66687aadf862bd776c8fc18b8e9f8e20089714856ee233b3902a591d0d5f2925`, hex-text hash different (FAIL by b194-N2); two-draw log = 2 → void; PowerShell throws before any bytes when a folder is missing or in git; valid run prints both sha256 `66687aad…` and `copies equal: True`; the real seed paths are never used | any other result, or any run that touches `C:\MG-private*` | `rt-r6-seed-checks.md`; `R6 \| PASS \| <time> EST \| RT \| zero-seed raw = decoded = 66687aad…; hex-text differs; 2-draw log void; PS guards throw before bytes; copies equal True` |
| R7 | 4c commands at HEAD (candidate SHA as named) | as 4c | as 4c | `rt-r7-grammar-cite.md`; `R7 \| PASS \| <time> EST \| RT \| blobs df56416b…/2ea9a5bc…; 9b52cb69d record; nine source blobs equal` |
| R8 | `git log --format='%H\|%an <%ae>\|%cn <%ce>\|%cI' -- 'docs/lab/research-review-audit/agents-1210b/b105/part-1-design-v*.md' > "$W/design-commits.txt"`; `git rev-list --first-parent HEAD > "$W/fp.txt"`; `cut -d'\|' -f1 "$W/design-commits.txt" \| while IFS= read -r h; do printf '%s %s\n' "$h" "$(grep -c -F -x "$h" "$W/fp.txt")"; done` | every design commit from v6 on listed with author, committer and first-parent flag (1 = on the line); the shared-identity limit stated | a commit not on the first-parent line (reported to research, b194-N1) | `rt-r8-author-list.md`; `R8 \| PASS \| <time> EST \| RT \| <k> design commits, all first-parent; shared identity noted` |
| R9 | `git cat-file blob HEAD:docs/lab/research-review-audit/agents-1210b/h1-staging/h1-runbook-v3.md \| sed -n 116,118p > "$W/st.txt"; sha256sum "$W/st.txt" \| cut -c1-64; wc -l < "$W/st.txt"; tr -cd '\r' < "$W/st.txt" \| wc -c; head -c -1 "$W/st.txt" > "$W/st-nolf.txt"; cmp <(cat "$W/st-nolf.txt"; printf '\n') "$W/st.txt" && echo "match after one LF"` | `4a1c4e66c325961e1190b6203bba990c2c145269025e58157622edd7624726c3`; 3 lines; 0 CR; the copy without a final LF matches after adding one LF (v2 step 1b match rule); content = design path, the §22 section list, the two comparison paths only | any other hash or content | `rt-r9-st-message.md`; `R9 \| PASS \| <time> EST \| RT \| template 4a1c4e66…, 3 lines, 0 CR, 1b rule both cases` |
| R10 | 4d commands on `<SCRIPTS>`; then on four planted copies (scratch files, never committed): one printing `id`, one reading `status`, one dropping requests from n on `failure_kind`, one without the timeout count; RT runs the same `awk`/`grep` lines on each | real blob: exactly 4d items 1-7; each planted copy is a FAIL found by the field list, the `"status"` count, the profile block or the missing count | a planted copy passes | `rt-r10-extraction-source.md`; `R10 \| PASS \| <time> EST \| RT \| <SCRIPTS> items 1-7 hold; 4 planted copies each FAIL` |
| R11 | 4e commands | as 4e | as 4e | `rt-r11-script-blobs.md`; `R11 \| PASS \| <time> EST \| RT \| autocrlf clone, 6 files lf, working = blob` |
| R12 | 4f commands | as 4f; if `<SCRIPTS>` and the table are unchanged at H1, the real 4f record may cite this one | as 4f | `rt-r12-wall-ms-source.md`; `R12 \| PASS \| <time> EST \| RT \| trace edaa92a5…; four builds MAPPABLE; allow-list equal` |
| R13 | `c=$(mktemp -d)/c; git clone -q "$R" "$c"; cd "$c"; o=docs/lab/research-review-audit/agents-1210b/h1-staging/dry-run-checklist-v3.md; echo x >> "$F"; echo y >> "$o"; git commit -q -m t1 -- "$o"; git show --name-only --format= HEAD; git add "$F"; echo z >> "$o"; git commit -q -m t2 -- "$o"; git show --name-only --format= HEAD; git diff --cached --name-only; git commit -q -m t3; git show --name-only --format= HEAD \| grep -c -F -x "$F"`; `cd "$R"` | t1 and t2 list only `$o`; after t2 the design is still staged (`git diff --cached` names it); the plain t3 commit lists the design (count 1), which the §0 check catches as a stop; nothing pushed | t1 or t2 includes the design | `rt-r13-interim-commit.md`; `R13 \| PASS \| <time> EST \| RT \| path-limited commits exclude the staged design; plain commit caught` |

## 4. Items for research and engineering (found while writing; none changes a design value)

1. **Late-file flag wording.** At `a858e8716` the roots script writes `flag: COMMITTED AFTER T_cut, listed and not
   counted: <path> (first added <time>)`, not runbook 3b's `flag: LATE <path> …`. 4a F searches both. The script
   record should state which `<SCRIPTS>` writes.
2. **Runbook 4f pass condition vs §146.** Runbook 4f fails on any binary with "source not recorded"; §146 (later) makes
   such rows "absent", counted per build, not a stop. This pack applies §146; research confirms before step 4.
   Lanes with no `binary_record` whose binary is not the frozen one (for example `reserve-build v2-evidence`,
   `E44-r2-analysis`) get build "not recorded" at the tip and so latency "absent".
3. **7c stop vs §146.** Runbook 7c stops on any changed count; §146 records a count changed only by roots-record text as
   caused by the copy. This pack keeps the stop as default (see 7c); research may rule otherwise before step 7.
4. **3c item 4 and fixed folder names.** The -i needles include common words; a folder name holding one cannot be
   reworded (7b note).
5. **`mg_evidence sha256` / `lane-files`.** No interface on any branch at writing time (0.6); placeholders only.
6. **P10.** Runbook v3 P10 still names trace blob `d821240a…`; note 001 replaces it with `edaa92a5…`; this pack uses
   `edaa92a5…`.
