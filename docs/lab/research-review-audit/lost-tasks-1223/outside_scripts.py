"""Row 17: scripts named in tracked research pages that are kept outside the repository, and whether each still exists.
python -I -X utf8 outside_scripts.py [--selftest] > outside-scripts.tsv
Only names are looked up on the disk; no script is opened. Names with a closed word are dropped before anything is read."""
import hashlib, os, re, subprocess, sys

CLOSED = re.compile(r'steer|holdout|codex|docs/lab/owner|idea-inventory|e-?43|e-?63|outside.scripts', re.I)
PLACE = re.compile(r'(?:[A-Z]:[/\\]GIT[/\\])?((?:MidiGenesis-(?:out|tmp)|out)[/\\][\w./\\-]+?\.(?:py|sh|ps1|lua))(?![\w])')
ROOT = 'C:/GIT/'


def places(text):
    return {m.group(1).replace('\\', '/') for m in PLACE.finditer(text) if not CLOSED.search(m.group(1))}


def full(p):
    return ROOT + ('MidiGenesis/' + p if p.startswith('out/') else p)


def digest(path):
    return hashlib.sha256(open(path, 'rb').read().replace(b'\r\n', b'\n')).hexdigest()


def second_copies():
    """hash -> path of every script in the private result store, closed folders left out"""
    found = {}
    for top, dirs, files in os.walk(ROOT + 'MidiGenesis-out'):
        dirs[:] = [d for d in dirs if not CLOSED.search(d) and d != '.git']
        for n in files:
            if n.endswith(('.py', '.sh', '.ps1', '.lua')) and not CLOSED.search(n):
                q = os.path.join(top, n).replace('\\', '/')
                found[digest(q)] = q[len(ROOT):]
    return found


def main():
    if '--selftest' in sys.argv:
        t = 'see `C:/GIT/MidiGenesis-tmp/a/b.py` and out/research-tools/x.py, MidiGenesis-tmp/a/r.json, MidiGenesis-tmp/holdout-x/y.py'
        assert places(t) == {'MidiGenesis-tmp/a/b.py', 'out/research-tools/x.py'}, places(t)
        print('selftest ok')
        return
    names = subprocess.run(['git', 'ls-files', 'docs/lab', 'scripts'], capture_output=True).stdout.decode('utf8').splitlines()
    tracked = {}
    for n in names:
        if not CLOSED.search(n):
            tracked.setdefault(os.path.basename(n), []).append(n)
    used, texts = {}, {}
    for n in names:
        if CLOSED.search(n) or not n.endswith(('.md', '.tsv', '.py', '.sh', '.json', '.csv', '.txt')) or not os.path.isfile(n):
            continue
        texts[n] = open(n, encoding='utf8', errors='replace').read()
        for p in places(texts[n]):
            used.setdefault(p, set()).add(n)
    copies = second_copies()
    print('script\ton_disk\tsha256_lf\tsame_bytes_in_repository\tsame_bytes_in_MidiGenesis-out\tpages_with_its_hash\tnamed_in_files\tfirst_page')
    for p in sorted(used):
        here = os.path.isfile(full(p))
        h = digest(full(p)) if here else ''
        twin = [t for t in tracked.get(os.path.basename(p), []) if here and os.path.isfile(t) and digest(t) == h]
        print('\t'.join([p, 'yes' if here else 'no', h, twin[0] if twin else '', copies.get(h, ''), str(sum(h[:8] in t for t in texts.values())) if h else '',
                         str(len(used[p])), min(used[p])]))


main()
