# MG-752 (R6-196) cli.r6_studio_client_cli_parity: every catalogued example and five refusal cases (locked unit, stale
# base, consent absent, budget exhausted, schema-invalid input) run once through the client and once as a direct
# `midigenesis_ws studio` call, on equal scratch copies with the same relative paths and pinned clock and seed. Exit
# codes (error classes) are identical; for every call that ran on both sides the envelopes are identical after the
# frozen normalisation of scripts/experiments/studio_volatile.json (volatile keys out, scratch paths anchored); a song
# workspace an example needs is created once and copied to both sides (`create` stamps the wall clock); an envelope
# that also differs between two direct CLI runs on equal copies is listed as product non-determinism, not a parity
# failure; a call
# the client refuses before any program starts (its offline provider rule or a schema check) must get the same exit
# from the CLI. `cmake -P` with -DPYTHON -DREPO -DWORK [-DWS] [-DSHARD=K/N]; offline, 0 USD; writes only below WORK.
# MG-1204: -DSHARD=K/N runs only the cases whose index i (catalog order, refusal cases last) has i mod N = K - 1; case
# ids (e000..) and assertions are unchanged; the four CTest shards together run every case once.
include("${CMAKE_CURRENT_LIST_DIR}/client_common.cmake")
if(NOT DEFINED SHARD OR SHARD STREQUAL "")
    set(SHARD "1/1")
endif()
mg_cl_need_ws(r6_studio_client_cli_parity)
mg_cl_py(s client_parity.py "${MG_CL_HEAD}
import subprocess
work, bin_dir, ws, songs, mocks, shard = sys.argv[1:7]
shard_k, shard_n = (int(x) for x in shard.split('/'))
# short session folder names: the client scratch path plus the archive export's staging and render names
# stays under the Windows 260-character path limit in deep build folders (e057 export failed with ws.archive.io)
sessions = work + '/s'
c = Client(session='p', bin=bin_dir, root=work, sessions=sessions)
api.provider_list(c)  # opens the session and keeps its catalog
sdir = Path(sessions) / 'p'
catalog = json.loads((sdir / 'catalog.json').read_text(encoding='utf-8'))
roots = {'client': sdir / 'scratch', 'direct': Path(work) / 'direct'}
env = studio.qt_env(Path(bin_dir))
PIN = ['--clock', '2026-01-01T00:00:00Z', '--seed', '7']
STEPS = '{\"command\":\"snapshot\"}\\n{\"command\":\"lock add\",\"params\":{\"kind\":\"region\",\"start_bar\":\"0\",\"end_bar\":\"1\",\"reason\":\"approved opening\"},\"base_revision\":{\"$ref\":\"1.revision\"}}\\n{\"command\":\"edit apply\",\"params\":{\"ops\":\"NOTE\"},\"base_revision\":{\"$ref\":\"2.revision\"}}\\n'
NOTE = '[{\"op\": \"add\", \"track\": 1, \"start\": 0, \"duration\": 240, \"pitch\": 38, \"velocity\": 88}]'

def ws_run(argv, cwd):
    return subprocess.run([ws] + argv, cwd=str(cwd), env=env, capture_output=True, stdin=subprocess.DEVNULL, timeout=300)

def prep(folder, case):
    folder.mkdir(parents=True)
    shutil.copyfile(songs + '/main-01.mgl', folder / 'song.mgl')
    (folder / 'out').mkdir()
    (folder / 'note.json').write_text(NOTE, encoding='utf-8')
    (folder / 'locked.jsonl').write_text(STEPS.replace('NOTE', folder.name + '/note.json'), encoding='utf-8')
    (folder / 'brief.json').write_text(json.dumps({'schema': 'mg.composer.brief/1', 'prompt': 'a calm piano piece'}))
    if case.get('project'):  # made once (create stamps the wall clock), then the same bytes on both sides
        proto = Path(work) / 'proto' / folder.name
        if not proto.is_dir():
            proto.mkdir(parents=True)
            d = folder.name
            ws_run(['create', d + '/proj', '--title', 'catalog example', '--json'], proto.parent)
            for setup in case.get('setup', []):
                ws_run(['studio'] + [a.replace('{d}', d) for a in setup] + PIN + ['--json'], proto.parent)
        shutil.copytree(proto / 'proj', folder / 'proj')

cases = []
for entry in catalog['commands']:
    for e in entry['examples']:
        cases.append({'label': entry['id'] + ': ' + e['description'][:60], 'id': entry['id'],
                      'args': e['args'][1:], 'project': '{project}' in e['args']})
M = '--provider', 'mock:' + mocks + '/ok.mock.json'
cases += [
    {'label': 'refusal: locked unit', 'id': 'run', 'args': ['run', '--script', '{d}/locked.jsonl', '--transcript',
     '{d}/t.jsonl', '--input', '{song}', '--json']},
    {'label': 'refusal: stale base', 'id': 'edit apply', 'args': ['edit', 'apply', '--ops', '{d}/note.json',
     '--base-revision', 'rev_00000000-0000-0000-0000-000000000000', '--input', '{song}', '--json']},
    {'label': 'refusal: consent absent', 'id': 'provider send', 'project': True,
     'args': ['provider', 'send', '--project', '{project}', '--prompt', 'hello', *M, '--json']},
    {'label': 'refusal: budget exhausted', 'id': 'provider send', 'project': True,
     'setup': [['consent', 'record', '--project', '{d}/proj', '--scope', 'mock', '--i-agree'],
               ['budget', 'set', '--project', '{d}/proj', '--session', 'studio', '--max-requests', '1',
                '--max-output-tokens', '10']],
     'args': ['provider', 'send', '--project', '{project}', '--prompt', 'hello', *M, '--json']},
    {'label': 'refusal: schema-invalid input', 'id': 'lab arm', 'args': ['lab', 'arm', '--arm', 'Z9', '--prompt', 'x',
     '--seed', '1', '--json']},
]
norm = Normalizer([(str(roots['client']), '{scratch}'), (str(roots['direct']), '{scratch}'),
                               (str(studio.REPO), '{repo}')])
counts = {'shard': shard, 'cases': sum(1 for k in range(len(cases)) if k % shard_n == shard_k - 1), 'both_ran': 0, 'refused_before_start': 0, 'identical': 0, 'product_nondeterministic': []}

def product_varies(case, d, argv, first):
    # A second direct run on a fresh equal copy: when the CLI itself differs from its own first run, the difference is
    # the product's (listed, not a client/CLI parity failure).
    again = Path(work) / 'again'
    shutil.rmtree(again, ignore_errors=True)
    prep(again / d, case)
    out = ws_run(['studio'] + argv, again).stdout
    return (norm(out) if out.strip() else None) != first

for k, case in enumerate(cases):
    if k % shard_n != shard_k - 1:
        continue
    d = f'e{k:03d}'
    for root in roots.values():
        prep(root / d, case)
    sub = {'{song}': d + '/song.mgl', '{outdir}': d + '/out', '{project}': d + '/proj', '{d}': d}
    argv = []
    for a in case['args']:
        for key, val in sub.items():
            a = a.replace(key, val)
        argv.append(a)
    if '--clock' not in argv:
        argv += PIN[:2]
    if '--seed' not in argv:
        argv += PIN[2:]
    direct = ws_run(['studio'] + argv, roots['direct'])
    words = list(entry_words := next(x['words'] for x in catalog['commands'] if x['id'] == case['id']))
    rest, kw, i = argv[len(words):], {}, 0
    pos = []
    while i < len(rest):
        t = rest[i]
        if not t.startswith('--'):
            pos.append(t)
            i += 1
            continue
        flag = i + 1 >= len(rest) or rest[i + 1].startswith('--')
        if t != '--json':
            name, value = t[2:].replace('-', '_'), True if flag else rest[i + 1]
            # an option given twice goes to the client as a list, which it writes out once per value
            kw[name] = value if name not in kw else (kw[name] if isinstance(kw[name], list) else [kw[name]]) + [value]
        i += 1 if flag else 2
    try:
        res = c.call(case['id'], *pos, expect=tuple(range(256)), **kw)
        got = (res.exit, norm(studio.canonical(res.envelope)) if res.envelope is not None else None)
        counts['both_ran'] += 1
    except StudioError as e:
        got = (e.exit, 'refused before start')
        counts['refused_before_start'] += 1
    want = (direct.returncode, norm(direct.stdout) if direct.stdout.strip() else None)
    if got[0] != want[0]:
        problem(f'{d} {case[\"label\"]}: client exit {got[0]}, CLI exit {want[0]}')
    elif got[1] != 'refused before start' and got[1] != want[1] and product_varies(case, d, argv, want[1]):
        counts['product_nondeterministic'].append(d + ' ' + case['id'])
    elif got[1] != 'refused before start' and got[1] != want[1]:
        # Normalizer returns str (op-normalize JSON text) or None; bytes are decoded for older callers
        a, b = (x.decode() if isinstance(x, bytes) else (x or '') for x in (got[1], want[1]))
        at = next((j for j in range(min(len(a), len(b))) if a[j] != b[j]), min(len(a), len(b)))
        problem(f'{d} {case[\"label\"]}: envelopes differ at {at}: client ...{a[max(0, at - 80):at + 80]} CLI ...{b[max(0, at - 80):at + 80]}')
    else:
        counts['identical'] += 1
print(json.dumps(dict(counts, problems=len(problems))))
" "${WORK}" "${BIN}" "${WS}" "${MG_CL_SONGS}" "${MG_CL_MOCKS}" "${SHARD}")
mg_op_report(r6_studio_client_cli_parity "${s_LAST}")
