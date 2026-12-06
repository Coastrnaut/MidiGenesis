# MG-752 (R6-196) governance.r6_studio_client_schema: planted invalid client requests are refused before any program
# starts, naming the command or field: an unknown command, a parameter outside the closed schema, an enum violation, a
# missing required parameter, a non-offline provider and a credential-like argument. Each gets one `rejected` record
# (no child record, no start in children.log) and a StudioError with the catalog's exit for its class; the transcript
# still verifies (chain and schema). `cmake -P` with -DPYTHON -DREPO -DWORK [-DWS].
include("${CMAKE_CURRENT_LIST_DIR}/client_common.cmake")
mg_cl_need_ws(r6_studio_client_schema)
file(COPY_FILE "${MG_CL_SONGS}/main-01.mgl" "${WORK}/song.mgl")
mg_cl_py(s client_schema.py "${MG_CL_HEAD}
work, bin_dir = sys.argv[1], sys.argv[2]
c = Client(session='schema', bin=bin_dir, root=work, sessions=work + '/sessions')
api.info(c, input=work + '/song.mgl')  # opens the session (catalog, version, one accepted call)
sdir = Path(work) / 'sessions' / 'schema'
cases = [  # (label, call, exit, code, field)
    ('unknown command', lambda: c.call('no such'), 2, 'op.usage.unknown_request', None),
    ('parameter outside the schema', lambda: api.info(c, colour='red', input='song.mgl'), 2, 'op.validation.params', 'colour'),
    ('enum violation', lambda: api.lab_arm(c, arm='Z9', prompt='x', seed=1), 2, 'op.validation.params', 'arm'),
    ('missing required', lambda: api.adherence(c, score='song.mgl'), 2, 'op.validation.params', 'plan'),
    ('cloud provider', lambda: api.mgl_repair(c, mgl='song.mgl', provider='claude'), 7, 'op.validation.provider', 'provider'),
    ('local provider', lambda: api.provider_send(c, project='p', prompt='hi', provider='local:qwen'), 7, 'op.validation.provider', 'provider'),
    ('credential-like argument', lambda: api.budget_check(c, prompt='sk-ant-' + 'x' * 30, input='song.mgl'), 5, 'op.validation.secret_like', None),
]
for label, call, exit_code, code, field in cases:
    before = len(records(sdir))
    starts = len((sdir / 'children.log').read_text().splitlines())
    try:
        call()
        problem(label + ': accepted')
        continue
    except StudioError as e:
        if (e.exit, e.code, e.field) != (exit_code, code, field):
            problem(f'{label}: got {(e.exit, e.code, e.field)}, expected {(exit_code, code, field)}')
    new = records(sdir)[before:]
    if [r['kind'] for r in new] != ['rejected'] or new[0]['code'] != code:
        problem(f'{label}: new records {[r[\"kind\"] for r in new]}, expected one rejected record with {code}')
    if len((sdir / 'children.log').read_text().splitlines()) != starts:
        problem(label + ': a program was started')
    if 'sk-ant-' in (sdir / 'transcript.jsonl').read_text() or 'sk-ant-' in (sdir / 'rejected.jsonl').read_text():
        problem(label + ': a credential-like value was recorded')
v = studio.op_verify(['--session', 'schema', '--sessions', work + '/sessions', '--root', work, '--chain', '--schema'])
if v['outcome'] != 'verified':
    problem('op verify: ' + json.dumps(v))
print(json.dumps({'cases': len(cases), 'problems': len(problems)}))
" "${WORK}" "${BIN}")
mg_op_report(r6_studio_client_schema "${s_LAST}")
