# Quickstart: re-run and check the MG-1099 count

The procedure reads git objects of one commit only. It walks no working tree, never lists or reads `out/` or the
sealed holdout, makes no network connection and needs no build. It writes only to an output folder you choose,
which must be outside the repository (for example a temporary folder). It changes nothing in the repository.

## Prerequisites

- A checkout of this repository that has commit 597bcf91886d61584134c2e1132257e5e3b81704 (`git cat-file -e 597bcf918`).
- Git for Windows (bash, awk, sed, sort, sha256sum).

## Step 1: classify (rule version 1)

Save the block below as `classify.sh` in your temporary folder (not in the repository) and run
`sh classify.sh <repo-root> 597bcf91886d61584134c2e1132257e5e3b81704 <outdir>`. It writes
`<outdir>/disposition-list.tsv` with one row per in-scope path (spec files still per file) plus its helper lists.

```sh
#!/bin/sh
# MG-1099 count procedure, rule version 1. Read-only: git object reads only. OUTDIR must be outside the repository.
# usage: classify.sh <repo> <rev> <outdir>
set -e
R="$1"; B="$2"; O="$3"
cd "$R"
mkdir -p "$O"
git -c core.quotepath=false ls-tree -r --name-only "$B" > "$O/tree.txt"
# scope
grep -E '^(docs|specs)/' "$O/tree.txt" > "$O/scope.txt" || true
grep -vE '^(docs|specs)/' "$O/tree.txt" | grep -iE '\.(md|markdown|rst|adoc|txt)$|(^|/)(LICENSE|NOTICE|COPYING)[^/]*$' | grep -v 'CMakeLists.txt$' >> "$O/scope.txt"
# readers: docs/ paths named in native, test, script and CI sources at the revision
git grep -ohE 'docs/[A-Za-z0-9_./-]+' "$B" -- src include tools tests cmake CMakeLists.txt CMakePresets.json scripts .github \
  | sed -E 's/^[0-9a-f]{40}://; s/[.,;:)]*$//; s#/+$##' | sort -u > "$O/readers.txt"
# ledger-cited paths (exact)
git show "$B:.autonomy/ledger.json" > "$O/ledger.json"
grep -oE '(docs|specs)/[A-Za-z0-9_./-]+' "$O/ledger.json" | sed 's/[.,;:]*$//' | sort -u > "$O/ledger_paths.txt"
# spec folder -> ledger state (spec_path precedes state inside each feature object)
awk '/"spec_path":/ {match($0,/specs\/[^"]+/); sp=substr($0,RSTART,RLENGTH); next}
     /"state":/ && sp!="" {match($0,/"state": "[^"]+"/); st=substr($0,RSTART+10,RLENGTH-11); print sp"\t"st; sp=""}' "$O/ledger.json" | sort -u > "$O/spec_state.txt"
# registration: paths named by tracked *frozen.json files
for f in $(grep -E 'frozen\.json$' "$O/tree.txt" | grep -v '^tests/'); do git show "$B:$f" | grep -oE '"docs/[^" ]+' | tr -d '"'; done | sort -u > "$O/frozen_named.txt"
# plan citations: docs/ paths named by the active Round 8 plan files and steer.md
git grep -ohE 'docs/[A-Za-z0-9_./-]+' "$B" -- docs/lab/engineering/rounds/round8 docs/lab/engineering/steer.md | sed -E 's/^[0-9a-f]{40}://; s/[.,;:)]*$//; s#/+$##' | sort -u > "$O/plancite.txt"
# generated: docs files with a generated header line
git grep -liE '^(<!-- )?(generated|auto-generated|this file is generated|do not edit)' "$B" -- docs | sed -E 's/^[0-9a-f]{40}://' | sort -u > "$O/generated.txt"

awk -F'\t' -v OFS='\t' \
  -v READERS="$O/readers.txt" -v LEDGER="$O/ledger_paths.txt" -v SPECST="$O/spec_state.txt" \
  -v FROZEN="$O/frozen_named.txt" -v GEN="$O/generated.txt" -v PLAN="$O/plancite.txt" '
BEGIN {
  while ((getline l < READERS) > 0) { rd[l]=1; n=split(l,pp,"/"); if (n>=3 && l!="docs/lab/engineering" && l!="docs/lab/engineering/rounds") rdp[l"/"]=1 }
  while ((getline l < LEDGER) > 0) led[l]=1
  while ((getline l < SPECST) > 0) { split(l,a,"\t"); sst[a[1]]=a[2] }
  while ((getline l < FROZEN) > 0) frz[l]=1
  while ((getline l < GEN) > 0) gen[l]=1
  while ((getline l < PLAN) > 0) { pc[l]=1; if (split(l,pq,"/")>=4 && l !~ /\.[A-Za-z0-9]+$/) pcp[l"/"]=1 }
  regfix["scripts/experiments/frozen.json"]=1; regfix["scripts/experiments/multiplicity_registry.json"]=1
  regfix["docs/lab/round6/experiments-r6.md"]=1; regfix["docs/lab/engineering/rounds/round6/claim-table-rules.md"]=1
  regfix["docs/lab/paper/v2/deviation-log.md"]=1; regfix["docs/lab/paper/deviations.md"]=1
  print "path","rule","class","disposition","target","owner","protection","in_count"
}
function owner(p) {
  if (p=="docs/lab/engineering/steer.md") return "PM"
  if (p ~ /^docs\/lab\/engineering\//) return "engineering"
  if (p ~ /^docs\/lab\//) return "research"
  if (p ~ /^specs\/rp-/) return "research"
  if (p=="LICENSE" || p=="CLAUDE.md" || p==".specify/memory/constitution.md" || p ~ /^docs\/licenses\//) return "owner"
  return "engineering"
}
function hasreader(p,   q) {
  if (p in rd) return 1
  q=p
  while (match(q,/\/[^\/]*$/)) { q=substr(q,1,RSTART-1); if ((q"/") in rdp) return 1 }
  return 0
}
function plandir(p,   q) { q=p; while (match(q,/\/[^\/]*$/)) { q=substr(q,1,RSTART-1); if ((q"/") in pcp) return 1 } return 0 }
function emit(p,rule,cls,disp,tgt,prot,inc,   o) {
  o=owner(p); if (o=="research" && disp !~ /^keep untouched/) o="research (proposal, research to confirm)"
  print p,rule,cls,disp,tgt,o,prot,inc
}
{
  p=$0; n=split(p,s,"/"); base=s[n]; lb=tolower(base)
  if (p ~ /^\.claude\// || (p ~ /^\.specify\// && p!=".specify/memory/constitution.md")) { emit(p,"R01","tool-config","out of count","-","approved exception (.specify/.claude tool config, skills, templates)",0); next }
  if (p ~ /^\.github\// || p ~ /^tools\/.*\/data\//) { emit(p,"R02","machine-resource","out of count","-","CI or tool data file",0); next }
  if ((p in regfix) || lb ~ /frozen\.json|deviation-log|deviations\.md|experiments-r6\.md|multiplicity_registry|claim-table-rules/ || (p in frz)) {
    if (p ~ /^tests\//) { emit(p,"R03","test-input-registration","keep untouched (protected)","-","test input carrying a registration name (repath.cpp kRegistrationWords); machine resource",0); next }
    emit(p,"R03","registration","keep untouched (protected)","-","registration: tools/ledger/repath.cpp kRegistrationFixed/kRegistrationWords or a path named by a tracked *frozen.json",1); next }
  if (p ~ /^docs\/lab\/engineering\/rounds\/round6\/(evidence-build\.json|evidence-build-preconditions\.json|freeze-env\.json|qt-listing\.txt)$/ || p ~ /^docs\/lab\/engineering\/rounds\/round6\/contracts\//) {
    emit(p,"R04","frozen-record","keep untouched (protected)","-","MG-769 freeze record 3b30d4a9b or frozen Round 6 contract",1); next }
  if (p ~ /^docs\/lab\/paper\//) { emit(p,"R05","paper","keep untouched (protected)","-","paper (research-owned originals, steer 11.10 Q9)",1); next }
  if (p=="LICENSE" || p ~ /^docs\/licenses\//) { emit(p,"R06","legal","keep untouched (protected)","-","licence and third-party notices (MIT preserved, constitution VII)",1); next }
  if (p ~ /^specs\//) {
    split(p,a,"/"); f="specs/" a[2]
    if (f=="specs/1099-mg-1099-documentation-consolidation-below-40-docs") { emit(p,"R07","spec-record","keep","-","this pilot own spec folder (MG-1099)",1); next }
    if (sst[f]=="pass") { emit(p,"R07","spec-record","keep untouched (protected)","-","gated spec (ledger state pass); retire only in Q6 signed waves after X06",1); next }
    if (f ~ /^specs\/rp-/) { emit(p,"R07","spec-record","keep untouched (protected)","-","research spec record (research ledger); Q6 waves only",1); next }
    st=(f in sst)? sst[f] : "unlisted"
    emit(p,"R07","spec-record","keep","-","spec folder ledger state " st "; unresolved or live, Q6 waves only after X06",1); next }
  if (p ~ /^docs\// && (p in led)) { emit(p,"R08","record-evidence","keep untouched (protected)","-","named in .autonomy/ledger.json (recorded feature evidence or check)",1); next }
  if (p ~ /^docs\/lab\/round6\// || p ~ /^docs\/lab\/engineering\/protocol\//) { emit(p,"R09","pinned-run-input","keep untouched (protected)","-","pinned RC1 run input (Round 6 registered material, protocol prompts) until X06 closeout",1); next }
  if (p=="CLAUDE.md" || p==".specify/memory/constitution.md") { emit(p,"R10","governance","keep","canonical instructions (absorbs agent runbooks)","-",1); next }
  if (p=="README.md" || p=="CONTRIBUTING.md") { emit(p,"R10","governance","keep","MG-1100 first-song entry and contributor guide","-",1); next }
  if (p=="docs/lab/engineering/steer.md") { emit(p,"R11","steering","keep","after X06: merge operative rules into CLAUDE.md, history by git ref","-",1); next }
  if (p ~ /^tests\//) {
    if (base ~ /^(README|SOURCE|NOTES)/) { emit(p,"R12","test-prose","keep","MG-1100 test READMEs","-",1); next }
    emit(p,"R13","machine-resource","out of count","-","test input under tests/ (fixture, planted case, expectation)",0); next }
  if (p ~ /^(examples|scripts)\//) { emit(p,"R14","tool-prose","keep","MG-1100 engineering guide (scripts) / composer examples","-",1); next }
  if (p in gen) { emit(p,"R15","generated","generated","generator named in the file header","-",1); next }
  if (hasreader(p)) { emit(p,"R16","machine-read","keep","retire or relocate only after reader migration (MG-1018/F02)","path named by src/tools/tests/cmake/scripts/CI code",1); next }
  if (p ~ /(^|\/)\.gitignore$/) { emit(p,"R17a","config","keep","docs/lab ignore rules (keep the private PDF cache untracked)","-",1); next }
  if (p !~ /^docs\/lab\/engineering\/rounds\/round8\// && p != "docs/lab/engineering/steer.md" && ((p in pc) || plandir(p))) { emit(p,"R17b","plan-cited","keep","retire only after the citing Round 8 feature or steering item is recorded","-",1); next }
  if (p ~ /^docs\/lab\/engineering\/research\/register\//) { emit(p,"R17","register-data","keep","relocation candidate: machine resource outside docs/ after reader migration","-",1); next }
  if (p ~ /^docs\/guides\//) { emit(p,"R18","public-guide","merge into MG-1100 first-song / composer guide","MG-1100 first-song guide","-",1); next }
  if (p ~ /^docs\/[^l][^\/]*\// || p=="docs/README.md") {
    if (lb ~ /\.md$/) { emit(p,"R18","public-reference","merge into MG-1100 reference","MG-1100 reference","-",1); next }
    emit(p,"R18","public-data","keep","machine resource (schema, grammar, registry, sample); relocation candidate","-",1); next }
  if (p ~ /^docs\/lab\/engineering\/rounds\/(round2|round3|round4|round5|round7|archive)\//) { emit(p,"R19","closed-round-history","retire","history by git ref","-",1); next }
  if (p ~ /^docs\/lab\/engineering\/rounds\/round8\//) { emit(p,"R20","active-plan","merge into MG-1100 engineering guide","MG-1100 engineering guide, then retire (master plan: prune when absorbed)","-",1); next }
  if (p ~ /^docs\/lab\/engineering\/rounds\/round6\/metric-cards\//) { emit(p,"R21","round6-evidence","merge into MG-1100 reference","MG-1100 reference (metrics), after X06 closeout","-",1); next }
  if (p ~ /^docs\/lab\/engineering\/rounds\//) { emit(p,"R21","round6-evidence","retire","after X06 evidence closeout; history by git ref","-",1); next }
  if (p ~ /^docs\/lab\/engineering\/(security|process)\// || p=="docs/lab/engineering/release/packaging.md") { emit(p,"R22","engineering-guide","merge into MG-1100 engineering guide","MG-1100 engineering guide","-",1); next }
  if (p ~ /^docs\/lab\/engineering\//) { emit(p,"R22","engineering-record","retire","history by git ref","-",1); next }
  if (p ~ /^docs\/lab\/agents\/(readiness|steering)\//) { emit(p,"R23","steering-history","retire","after X06; history by git ref","-",1); next }
  if (p ~ /^docs\/lab\/agents\//) { emit(p,"R23","navigation-duplicate","merge into CLAUDE.md","CLAUDE.md role sections (single canonical instructions)","-",1); next }
  if (p ~ /^docs\/lab\/process\//) { emit(p,"R24","process","merge into MG-1100 engineering guide","MG-1100 engineering guide","-",1); next }
  if (p ~ /^docs\/lab\/reference\//) { emit(p,"R25","reference","merge into MG-1100 reference","MG-1100 reference","-",1); next }
  if (p ~ /^docs\/lab\/(design|prompt-kit)\// || p ~ /^docs\/lab\/(songwriter-guide|production-strategy|engine-cookbook)\.md$/) { emit(p,"R26","composer-guidance","merge into MG-1100 composer guide","MG-1100 composer guide","-",1); next }
  if (p=="docs/lab/README.md") { emit(p,"R26","navigation-duplicate","merge into MG-1100 research guide","MG-1100 research guide","-",1); next }
  if (p ~ /^docs\/lab\//) { emit(p,"R27","research-history","retire","history by git ref (research to confirm)","-",1); next }
  emit(p,"R99","unknown","unknown","-","-",1)
}' "$O/scope.txt" > "$O/disposition-list.tsv"
```

## Step 2: build the two committed lists

```sh
T=<outdir>/disposition-list.tsv
{ printf 'path\trule\tclass\tdisposition\ttarget\towner\tin_count\n'
  awk -F'\t' -v OFS='\t' 'NR>1&&$1!~/^specs\//{print $1,$2,$3,$4,$5,$6,$8}' $T | sort; } > disposition-list.tsv
{ printf 'spec_folder\tfiles\tledger_state\tdisposition\towner\n'
  awk -F'\t' -v OFS='\t' 'NR>1&&$1~/^specs\//{split($1,a,"/"); f="specs/"a[2]; n[f]++; d[f]=$4; o[f]=$6; st="pass";
    if($7~/ledger state [a-z_]+;/){s=$7; sub(/.*ledger state /,"",s); sub(/;.*/,"",s); st=s}
    else if($7~/research spec/) st="research ledger"; s2[f]=st}
    END{for(f in n) print f,n[f],s2[f],d[f],o[f]}' $T | sort; } > spec-folders.tsv
```

Run this with the C locale for `sort` (`LC_ALL=C`) if your shell's default locale orders paths differently.

## Step 3: compare with the record

```sh
F=specs/1099-mg-1099-documentation-consolidation-below-40-docs
git show HEAD:$F/disposition-list.tsv | diff - disposition-list.tsv && echo "disposition list: identical"
git show HEAD:$F/spec-folders.tsv | diff - spec-folders.tsv && echo "spec folders: identical"
```

Expected: both identical (SC-001).

## Step 4: structural checks

```sh
L=disposition-list.tsv
awk -F'\t' 'NR>1' $L | cut -f1 | sort | uniq -d | wc -l                                  # 0 duplicate paths (SC-002)
awk -F'\t' 'NR>1 && ($4=="" || $6=="" || $2=="")' $L | wc -l                             # 0 rows missing a field
awk -F'\t' '$2=="R99"' $L | wc -l                                                         # 0 unknown (FR-008)
awk -F'\t' 'NR>1 && $7==1' $L | wc -l                                                     # 2898 owner-rule headline
awk -F'\t' 'NR>1 {s+=$2} END {print s}' spec-folders.tsv                                  # 10638 spec files
awk -F'\t' 'NR>1 && $2~/^R0[3-9]$/ && $3!="spec-record" && $4!~/untouched/' $L | wc -l    # 0 protected rows not untouched (SC-003)
awk -F'\t' 'NR>1 && $2=="R16" && $4~/^(retire|merge)/' $L | wc -l                         # 0 read paths proposed for retire/merge
```

## Step 5: zero-change check

```sh
git diff --name-only 597bcf91886d61584134c2e1132257e5e3b81704 HEAD | grep -v "^$F/" | wc -l   # 0 (SC-004)
```

Expected: 0 files changed outside the feature folder.
