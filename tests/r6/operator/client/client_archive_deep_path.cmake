# MG-1283 cli.r6_studio_client_archive_deep_path: the same deep-path archive export, once through the studio client
# and once as a direct `midigenesis_ws studio export` call, at the same depth on both sides (each side's export folder
# is padded to the same absolute length, 200 characters, and TEMP is one shared folder of that length). On Windows
# both sides refuse with the same exit and error code ws.archive.path_too_long, and both messages name the path-length
# cause (characters, the 259 limit) and neither speaks of permission or extraction; elsewhere both export. `cmake -P`
# with -DPYTHON -DREPO -DWORK [-DWS]; offline, 0 USD; writes only below WORK.
include("${CMAKE_CURRENT_LIST_DIR}/client_common.cmake")
mg_cl_need_ws(r6_studio_client_archive_deep_path)
mg_cl_py(s client_archive_deep_path.py "${MG_CL_HEAD}
import subprocess
work, bin_dir, ws, songs = sys.argv[1:5]
LENGTH = 200

def padded(parent, prefix):
    name = prefix + 'd' * (LENGTH - len(str(Path(parent))) - 1 - len(prefix))
    if len(name) <= len(prefix):
        problem(f'the work folder is too deep for a {LENGTH}-character export folder')
        sys.exit(0)
    folder = Path(parent) / name
    folder.mkdir(parents=True)
    return folder

temp = padded(work, 't')
os.environ['TEMP'] = os.environ['TMP'] = os.environ['TMPDIR'] = str(temp)
c = Client(session='p', bin=bin_dir, root=work, sessions=work + '/s')
api.provider_list(c)  # opens the session and its scratch folder
roots = {'client': Path(work) / 's' / 'p' / 'scratch', 'direct': Path(work) / 'direct'}
env = studio.qt_env(Path(bin_dir))
outs = {}
for side, root in roots.items():
    root.mkdir(parents=True, exist_ok=True)
    r = subprocess.run([ws, 'import', songs + '/main-01.mgl', '--into', 'p', '--json'], cwd=str(root), env=env,
                       capture_output=True, stdin=subprocess.DEVNULL, timeout=300)
    if r.returncode != 0:
        problem(f'{side}: import exit {r.returncode}')
    outs[side] = padded(root, 'o')
if len(str(outs['client'])) != len(str(outs['direct'])):
    problem('the two export folders are not equally deep')

try:
    res = c.call('export', project='p', format='archive', out=outs['client'].name, expect=tuple(range(256)))
    got = (res.exit, ((res.envelope or {}).get('error') or {}).get('code'), ((res.envelope or {}).get('error') or {}).get('message') or '')
except StudioError as e:
    got = (e.exit, e.code, str(e))
d = subprocess.run([ws, 'studio', 'export', '--project', 'p', '--format', 'archive', '--out', outs['direct'].name, '--json'],
                   cwd=str(roots['direct']), env=env, capture_output=True, stdin=subprocess.DEVNULL, timeout=300)
doc = json.loads(d.stdout) if d.stdout.strip() else {}
want = (d.returncode, (doc.get('error') or {}).get('code'), (doc.get('error') or {}).get('message') or '')
if got[0] != want[0] or got[1] != want[1]:
    problem(f'client exit {got[0]} code {got[1]}, CLI exit {want[0]} code {want[1]}')
if os.name == 'nt':
    for side, (code, err, msg) in (('client', got), ('CLI', want)):
        if code != 7 or err != 'ws.archive.path_too_long':
            problem(f'{side}: exit {code} code {err}, want 7 ws.archive.path_too_long ({msg})')
        if 'characters' not in msg or '259' not in msg or 'permission' in msg.lower() or 'extracted' in msg.lower():
            problem(f'{side}: the message does not name the path-length cause: {msg}')
elif got[0] != 0 or want[0] != 0:
    problem(f'no path limit here: client exit {got[0]}, CLI exit {want[0]}')
print(json.dumps({'client': got[:2], 'cli': want[:2], 'problems': len(problems)}))
" "${WORK}" "${BIN}" "${WS}" "${MG_CL_SONGS}")
mg_op_report(r6_studio_client_archive_deep_path "${s_LAST}")
