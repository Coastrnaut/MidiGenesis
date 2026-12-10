#!/bin/sh
# Tests sweep.py on planted fixtures built under ./fixtures, removed at the end (KEEP=1 keeps them).
# Fake key values are assembled at run time so that no tracked file contains one.
set -u
here=$(cd "$(dirname "$0")" && pwd)
fx="$here/fixtures"; repo="$fx/repo"; tmpd="$fx/tmpdir"
PY="python -I -B $here/sweep.py"
rm -rf "$fx"; mkdir -p "$repo" "$tmpd"
p1=sk-; fake="${p1}ant-FAKE0000000000000000000000TEST"   # sk-ant pattern, 20+ chars
hold=hold; hold="${hold}out"                               # the excluded name, built here too

cd "$repo" || exit 1
git init -q . && git config user.email t@example.invalid && git config user.name t && git config core.autocrlf false
mkdir -p notes src "zz-$hold-dir"
echo "plain text" > src/a.txt
echo "nothing here" > src/b.txt
echo "example: $fake" > notes/placeholder.txt                  # known placeholder, 1 match
echo "planted $fake" > "r6-$hold-placeholder.txt"              # holdout-named: excluded, never printed
echo "ignored.log" > .gitignore
python -I -B -c "import zipfile,sys; z=zipfile.ZipFile('bundle.zip','w'); z.writestr('inner/k.txt','x '+sys.argv[1]); z.writestr('$hold-m.txt',sys.argv[1]); z.close()" "$fake"
git add -A 2>/dev/null && git commit -qm fixture >/dev/null 2>&1
echo "ignored $fake" > ignored.log
echo "untracked text" > new.txt
mkdir -p "$tmpd/a/$hold-x" && echo "$fake" > "$tmpd/a/$hold-x/k.txt" && echo ok > "$tmpd/a/f.txt" && echo ok > "$tmpd/g.txt"
cd "$here" || exit 1

pass=0; fail=0
check() {  # name expected-rc actual-rc output-file
  if [ "$2" = "$3" ] && ! grep -q "FAKE0000" "$4" && ! grep -Eqi "r6-$hold|$hold-(dir|m|x)" "$4"; then
    pass=$((pass+1)); echo "ok   $1 (rc $3)"
  else
    fail=$((fail+1)); echo "FAIL $1 (want rc $2, got $3)"; cat "$4"
  fi
}
out="$fx/out.txt"
indep=$(git -C "$repo" ls-files | grep -iv "$hold" | wc -l | tr -d ' ')
echo "independent shell count (tracked): $indep"

$PY git "$repo" --expect "$indep" --placeholder notes/placeholder.txt=1 --placeholder bundle.zip=1 > "$out"; check "T1 pass, holdout excluded 1" 0 $? "$out"
grep -q "holdout-named excluded 1; guard 0" "$out" || { fail=$((fail+1)); echo "FAIL T1 excluded count"; cat "$out"; }
grep -q "zip members scanned 1, holdout-named excluded 1" "$out" || { fail=$((fail+1)); echo "FAIL T1 zip member exclusion"; }
cat "$out"
$PY git "$repo" > "$out"; check "T2 match without placeholders" 3 $? "$out"
grep -q "MATCH notes/placeholder.txt count 1" "$out" || { fail=$((fail+1)); echo "FAIL T2 path line"; }
$PY git "$repo" --pathspec ':(icase)nothing-here/' > "$out"; check "T3 zero count" 2 $? "$out"
$PY git "$repo" --expect 99 --placeholder notes/placeholder.txt=1 --placeholder bundle.zip=1 > "$out"; check "T4 expect mismatch" 2 $? "$out"
$PY git "$repo" --test-skip-name-filter > "$out"; check "T5 guard fires" 2 $? "$out"
$PY git "$repo" --lists untracked,ignored --placeholder ignored.log=1 > "$out"; check "T6 untracked+ignored" 0 $? "$out"
cat "$out"
mv "$repo/src/b.txt" "$fx/b.moved"
$PY git "$repo" --placeholder notes/placeholder.txt=1 --placeholder bundle.zip=1 > "$out"; check "T7 file missing on disk" 2 $? "$out"
$PY git "$repo" --require-clean > "$out"; check "T8 require-clean refuses" 2 $? "$out"
mv "$fx/b.moved" "$repo/src/b.txt"
dindep=$(find "$tmpd" -iname "*$hold*" -prune -o -type f -print | wc -l | tr -d ' ')
$PY dir "$tmpd" --expect "$dindep" > "$out"; check "T9 dir walk prunes holdout dir" 0 $? "$out"
cat "$out"
h=$(printf %s "${p1}ant-FAKE0000000000000000000000TEST" | sha256sum | cut -d' ' -f1)
$PY git "$repo" --pathspec src/ --key-sha256 "$h" > "$out"; check "T10 key hash, clean subset" 0 $? "$out"
echo "$fake" > "$repo/src/a.txt"
$PY git "$repo" --pathspec src/ --key-sha256 "$h" --lists tracked > "$out"; check "T11 key hash match in working file" 3 $? "$out"

[ "${KEEP:-0}" = 1 ] || rm -rf "$fx"
echo "passed $pass, failed $fail"
[ "$fail" = 0 ]
