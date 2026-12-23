"""Row 1: which stored offline runs name the C runtime, the system version or the processor?
python -I -X utf8 run_machine.py [--selftest]
Every file of a bundle is searched except those named like a prompt, reply, request log or a closed folder."""
import collections, json, os, re, sys, zipfile

RUNS = 'C:/GIT/MidiGenesis-out/rc1/offline/'
SKIP = re.compile(r'holdout|steer|wire|prompt|repl(y|ies)|transcript|\.(mid|wav|zip|png|db|sqlite)$', re.I)
SIGNS = {'system': re.compile(rb'Windows 1[01]|Windows-1[01]|"os(_version)?"\s*:|Microsoft Windows|10\.0\.26(?!100\.10248)\d{3}'),
         'processor': re.compile(rb'Ryzen|Core\(TM\)|GenuineIntel|AuthenticAMD|"(cpu|processor)"\s*:|PROCESSOR_', re.I),
         'runtime': re.compile(rb'ucrtbase \d')}


def signs(data):
    return {k for k, p in SIGNS.items() if p.search(data)}


if '--selftest' in sys.argv:
    assert signs(b'{"os": "Windows 11"}') == {'system'} and signs(b'"cpu": "x"') == {'processor'}
    assert signs(b'"cpuUserSeconds": 5.0') == set()  # processor time is no processor
    assert signs(b'"math_runtime": "ucrtbase 10.0.26100.10248"') == {'runtime'} and signs(b'"cost": 1') == set()
    print('selftest ok')
    sys.exit()

count, versions, where, files, skipped = collections.Counter(), collections.Counter(), {}, 0, 0
for run in sorted(os.listdir(RUNS)):
    if SKIP.search(run) or not os.path.isfile(RUNS + run + '/bundle.zip'):
        continue
    count['bundles'] += 1
    found = set()
    with zipfile.ZipFile(RUNS + run + '/bundle.zip') as z:
        for n in z.namelist():
            if SKIP.search(n):
                skipped += 1
                continue
            files += 1
            data = z.read(n)
            for s in signs(data):
                found.add(s)
                where.setdefault(s, collections.Counter())[re.sub(r'\d+', 'N', n)] += 1
            if n == 'environment/environment.json':
                versions[json.loads(data)['runtime']['math_runtime']] += 1
    for s in found:
        count[s] += 1
print(dict(count), 'files searched', files, 'left out by name', skipped)
print('runtime versions:', dict(versions))
for s in where:
    print(s, where[s].most_common(6))
