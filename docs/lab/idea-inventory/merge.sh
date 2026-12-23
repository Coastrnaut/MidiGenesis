#!/bin/bash
# Cannot run again: its input files were deleted on 2026-12-23 (owner: "cleanup the 390 leftover files"). They are in Git at f35737a32e; the outputs are committed.
# Merge every part: merged/ideas.tsv (uniform 11 columns), merged/coverage.tsv, four counts.
set -e
cd /c/GIT/MidiGenesis/.claude/worktrees/research-paper/docs/lab/idea-inventory
out=merged; mkdir -p $out
cw=$(mktemp)
for p in parts/*/; do cat ${p}crosswalk-*.tsv 2>/dev/null | tr -d '\r' | awk -F'\t' '$1!="id"'; done > $cw
{ printf 'id\tpart\tsource\tsummary\tkind\tstatus\tevidence\tfinding_key\tcrosswalk\tdecision_record\tdetail\n'
  for p in parts/*/; do p=${p%/}; n=${p#parts/}; [ -f $p/ideas.tsv ] || continue
    tail -n +2 $p/ideas.tsv | tr -d '\r' | awk -F'\t' -v OFS='\t' -v part=$n -v cwf=$cw '
      BEGIN{while((getline l < cwf)>0){split(l,a,"\t"); k[a[1]]=a[2]"\t"a[3]"\t"a[4]}}
      NF==0{next}
      { if(NF>=16){x=$14"\t"$15"\t"$16; last=13} else {x=($1 in k)?k[$1]:"\tMISSING\t"; last=NF}
        d=""; for(i=7;i<=last;i++) d=d (d==""?"":" | ") $i
        print $1, part, $2, $3, $4, $5, $6, x, d }'
  done; } > $out/ideas.tsv
{ head -1 parts/rr-s13/coverage.tsv | tr -d '\r' | awk '{print $0"\tpart"}'
  for p in parts/*/; do p=${p%/}; n=${p#parts/}; [ -f $p/coverage.tsv ] || continue
    tail -n +2 $p/coverage.tsv | tr -d '\r' | awk -v part=$n 'NF{print $0"\t"part}'; done; } > $out/coverage.tsv
rm $cw
awk -F'\t' 'NR>1{t++; c=$9; if(c=="MISSING")m++; else if(c~/^b:new/)nw++; else if(c~/^b:/)am++; else if(c~/^a:/)a++; else if(c~/^c/)cc++; else o++}
  END{printf "raw ideas %d\nnew feature proposals (b:new) %d\namendments to named items (b:<id>) %d\nother dispositions %d (a verified coverage %d, c no destination yet %d)\ncheck: missing crosswalk %d, unrecognised %d\n",t,nw,am,a+cc,a,cc,m,o}' $out/ideas.tsv
awk -F'\t' 'NF!=11{b++} END{print "check: rows not 11 columns:", b+0}' $out/ideas.tsv
awk -F'\t' 'NR>1{print $1}' $out/ideas.tsv | sort | uniq -d | wc -l | sed 's/^/check: ids used in more than one row: /'
