# MG-752 (R6-196) cli.r6_operator_authored_replay (replaces the cut entries E53/E55, lead decision D4): the driver
# authors one client script per plan item 004 song (deduplicated by the song's sha256) from the cookbook families that take a
# single song (inspect: info and analyze; calibration: lab plant; persistence: an atomic `studio run --script`), runs
# it, replays its recorded call list agent-free and script-free on a fresh scratch (`op replay`, MG-740) and re-executes
# the script in a new session. Every lint-clean script: replay `replayed` with every step identical, identical result
# file on re-execution, and 0 unrecorded calls (program starts the client counted in children.log without a client
# child record). Three planted hazard scripts (unseeded random, wall-clock, post-processing after the last call) must
# each be flagged by the lint or reported as a mismatch. `cmake -P` with -DPYTHON -DREPO -DWORK [-DWS] [-DSHARD=K/N];
# offline, 0 USD. MG-1204: -DSHARD=K/N runs only the units whose index u has u mod N = K - 1 (units: the deduplicated
# songs in sorted order, then the three hazards); names, checks and messages are unchanged.
include("${CMAKE_CURRENT_LIST_DIR}/../client/client_common.cmake")
if(NOT DEFINED SHARD OR SHARD STREQUAL "")
    set(SHARD "1/1")
endif()
mg_cl_need_ws(r6_operator_authored_replay)
mg_cl_py(s authored_replay.py "${MG_CL_HEAD}
import hashlib, subprocess
work, bin_dir, songs, shard = sys.argv[1:5]
shard_k, shard_n = (int(x) for x in shard.split('/'))
unit = [-1]
def mine():
    unit[0] += 1
    return unit[0] % shard_n == shard_k - 1
TEMPLATE = '''import json, os, sys
from pathlib import Path
sys.path.insert(0, os.environ['MG_EXPERIMENTS'])
from studio import Client, api
song, bin_dir, root, session, out = sys.argv[1:6]
c = Client(session=session, bin=bin_dir, root=root, sessions=root + '/sessions')
pin = dict(clock='2026-01-01T00:00:00Z', seed=7)
rows = {'info': api.info(c, input=song, **pin).content_hash}
rows['analyze'] = api.analyze(c, input=song, all=True, **pin).envelope['result']
rows['plant'] = api.lab_plant(c, song=song, transform='transpose', level=2, seed=7, out='planted.mgproj',
                              labels_out='labels.json').envelope['result']
scratch = Path(root) / 'sessions' / session / 'scratch'
(scratch / 'steps.jsonl').write_text('{\"command\":\"snapshot\"}' + chr(10), encoding='utf-8')
rows['run'] = api.run(c, script='steps.jsonl', transcript='run.jsonl', atomic=True, input=song, **pin).envelope['result']['outcome']
HAZARD
Path(out).write_text(json.dumps(rows, sort_keys=True, indent=1), encoding='utf-8')
'''
HAZARDS = {
    'unseeded-random': ('import random', \"rows['pick'] = random.choice(['a', 'b', 'c'])\"),
    'wall-clock': ('import time', \"rows['at'] = time.time()\"),
    'post-processing': ('', \"rows['pid'] = os.getpid()  # after the last recorded call, outside the transcript\"),
}
env = dict(os.environ)
def run_script(script, song, session, out):
    p = subprocess.run([sys.executable, '-I', str(script), song, bin_dir, work, session, str(out)], env=env,
                       capture_output=True, stdin=subprocess.DEVNULL, timeout=600)
    if p.returncode != 0:
        problem(f'{script.parent.name} {session}: exit {p.returncode}: {p.stderr.decode(errors=\"replace\")[-800:]}')
    return p.returncode == 0

def check(name, script, song):
    # (lint rules, replay ok, re-execution identical, unrecorded calls) of one authored script.
    folder = script.parent
    lint = sorted({f['rule'] for f in lint_findings(folder, work)})
    ok_a = run_script(script, song, name + '-a', folder / 'result-a.json')
    ok_b = run_script(script, song, name + '-b', folder / 'result-b.json')
    if not (ok_a and ok_b):
        return lint, False, False, 0
    rp = op('replay', '--session', name + '-a', '--sessions', work + '/sessions', '--fresh', work + '/fresh/' + name)
    replay_ok = rp['outcome'] == 'replayed' and all(st['verdict'] == 'identical' for st in rp.get('steps', []))
    same = (folder / 'result-a.json').read_bytes() == (folder / 'result-b.json').read_bytes()
    unrecorded = 0
    for sess in (name + '-a', name + '-b'):
        sdir = Path(work) / 'sessions' / sess
        starts = len((sdir / 'children.log').read_text().splitlines())
        recorded = sum(1 for r in records(sdir) if r['kind'] == 'child' and 'client' in r)
        unrecorded += starts - recorded
    return lint, replay_ok, same, unrecorded

seen, counts = set(), {'songs': 0, 'scripts': 0, 'calls_replayed': 0, 'unrecorded': 0, 'hazards_flagged': 0}
for song in sorted(Path(songs).glob('*.mgl')):
    counts['songs'] += 1
    digest = hashlib.sha256(song.read_bytes()).hexdigest()
    if digest in seen:
        continue
    seen.add(digest)
    if not mine():
        continue
    name = song.stem
    script = Path(work) / 'scripts' / name / 'run.py'
    script.parent.mkdir(parents=True)
    script.write_text(TEMPLATE.replace('HAZARD', ''), encoding='utf-8')
    lint, replay_ok, same, unrecorded = check(name, script, str(song))
    counts['scripts'] += 1
    counts['unrecorded'] += unrecorded
    if lint:
        problem(f'{name}: lint findings {lint} on an authored script')
    if not replay_ok:
        problem(f'{name}: op replay is not replayed with every step identical')
    else:
        counts['calls_replayed'] += 4
    if not same:
        problem(f'{name}: re-execution gave a different result file')
    if unrecorded:
        problem(f'{name}: {unrecorded} unrecorded calls')
for hazard, (imp, line) in HAZARDS.items():
    if not mine():
        continue
    script = Path(work) / 'scripts' / ('hazard-' + hazard) / 'run.py'
    script.parent.mkdir(parents=True)
    script.write_text(TEMPLATE.replace('import json, os, sys', 'import json, os, sys' + (chr(10) + imp if imp else ''))
                      .replace('HAZARD', line), encoding='utf-8')
    lint, replay_ok, same, unrecorded = check('hazard-' + hazard, script, songs + '/main-01.mgl')
    flagged = bool(lint) or not replay_ok or not same
    counts['hazards_flagged'] += flagged
    print(f'hazard {hazard}: lint {lint}, replay identical {replay_ok}, result identical {same}')
    if not flagged:
        problem(f'hazard {hazard}: neither flagged by the lint nor reported as a mismatch')
print(json.dumps(dict(counts, shard=shard, problems=len(problems))))
" "${WORK}" "${BIN}" "${MG_CL_SONGS}" "${SHARD}")
mg_op_report(r6_operator_authored_replay "${s_LAST}")
