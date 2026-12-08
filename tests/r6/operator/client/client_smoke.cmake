# MG-752 (R6-196) cli.r6_studio_client_smoke: a client session on a scratch copy of an R6-004 song with the mock
# provider: accepted calls return the mg.studio.cli/1 envelope, a failing call raises StudioError with its exit and
# diagnostic code (recorded once, never retried), every call's child record carries the `client` object (command id,
# arguments digest, envelope sha256, revision content hash), the transcript verifies against its schema, and an
# agent-free `op replay` of the session is `replayed`. `cmake -P` with -DPYTHON -DREPO -DWORK [-DWS]; offline, 0 USD.
include("${CMAKE_CURRENT_LIST_DIR}/client_common.cmake")
mg_cl_need_ws(r6_studio_client_smoke)
mg_cl_py(s client_smoke.py "${MG_CL_HEAD}
work, bin_dir, songs, mocks = sys.argv[1:5]
sessions = work + '/sessions'
c = Client(session='smoke', bin=bin_dir, root=work, sessions=sessions)
sdir = Path(sessions) / 'smoke'
pin = dict(clock='2026-01-01T00:00:00Z', seed=7)
r = api.info(c, input=songs + '/main-01.mgl', **pin)  # opens the session; then the operator places the scratch copy
shutil.copyfile(songs + '/main-01.mgl', sdir / 'scratch' / 'song.mgl')
calls = [r, api.analyze(c, input='song.mgl', all=True, **pin), api.lab_retry(c, script=mocks + '/ok.mock.json'),
         api.lock_add(c, kind='region', start_bar='0', end_bar='1', reason='approved opening', input='song.mgl',
                      dry_run=True, **pin)]
for res in calls:
    if res.envelope.get('schema') != 'mg.studio.cli/1' or res.exit != 0 or not res.envelope.get('ok'):
        problem(f'{res.command_id}: envelope {res.envelope.get(\"schema\")} exit {res.exit}')
if not calls[2].envelope['result'].get('is_mock'):
    problem('lab retry did not run the mock provider')
try:
    api.info(c, input='missing.mgl', **pin)
    problem('a missing input was accepted')
except StudioError as e:
    if e.exit != 3 or not e.code:
        problem(f'failing call: exit {e.exit} code {e.code}')
recs = [x for x in records(sdir) if x['kind'] == 'child' and x['template'] == 'studio']
if len(recs) != 5 or any(set(x.get('client', {})) != {'command_id', 'args_sha256', 'envelope_sha256',
                                                      'revision_content_hash'} for x in recs):
    problem(f'{len(recs)} studio child records, expected 5 each with a client object')
if [x['client']['command_id'] for x in recs] != ['info', 'analyze', 'lab retry', 'lock add', 'info']:
    problem('client command ids ' + str([x.get('client', {}).get('command_id') for x in recs]))
if recs[0]['client']['revision_content_hash'] != r.content_hash or r.content_hash is None:
    problem('revision content hash not recorded')
if len((sdir / 'children.log').read_text().splitlines()) != 5:
    problem('children.log does not count 5 starts')
v = op('verify', '--session', 'smoke', '--sessions', sessions, '--root', work, '--chain', '--schema')
if v['outcome'] != 'verified':
    problem('op verify: ' + json.dumps(v))
rp = op('replay', '--session', 'smoke', '--sessions', sessions, '--fresh', work + '/fresh')
if rp['outcome'] != 'replayed':
    problem('op replay: ' + json.dumps({k: rp.get(k) for k in ('outcome', 'first_mismatch', 'steps', 'error')})[:2000])
print(json.dumps({'calls': len(recs), 'replay': rp['outcome'], 'problems': len(problems)}))
" "${WORK}" "${BIN}" "${MG_CL_SONGS}" "${MG_CL_MOCKS}")
mg_op_report(r6_studio_client_smoke "${s_LAST}")
