# Lead fix 11:10: alloc rows with an empty acceptance take the reviewed residual (full-review col 15) as AC1; when the
# residual is only "whole promise", the promise text from research-current.tsv col 6 is used. The AC requires a test
# assertion that fails when the behaviour is planted out. The header line is dropped (allocate reads data rows only).
BEGIN{FS=OFS="\t"}
FILENAME ~ /research-current/ { prom[$1]=$6; next }
FILENAME ~ /full-review/ { if(FNR>1) res[$1]=$15; next }
FNR==1{next}
$6==""{ id=$1; sub(/^[^:]*:/,"",id); r=res[id]; if(r=="" || r=="whole promise") r="whole promise: " prom[id];
        if(r=="whole promise: "){ print "NO_TEXT\t" $1 > "/dev/stderr"; print; next }
        $6="AC1: " r " -- covered by a test assertion that fails when the behaviour is planted out." }
{print}
