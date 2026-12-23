# MG-4204: a song asked for in 6/8 or 12/8 is asked for with the TEMPO number to write. Every hash marked "recorded" was
# made with a build from before MG-4204. Part 1: every sheet and the short create request name the number (AC-1). Part 2:
# 4/4 and 3/4 keep their bytes (AC-2); a pool from before keeps its bytes, its plan hash and its approval, and the pool
# imported again needs a new one (AC-4). Part 3: factory post remarks a song that starts at the felt number, and changes
# nothing else (AC-3). Synthetic data and the mock route only; nothing is sent.
cmake_minimum_required(VERSION 3.25)
file(REMOVE_RECURSE "${DIR}")
file(MAKE_DIRECTORY "${DIR}")
function(run expected)
    execute_process(COMMAND "${EXE}" ${ARGN} RESULT_VARIABLE status OUTPUT_VARIABLE reply ERROR_VARIABLE err)
    if(NOT status MATCHES "^(${expected})$")
        message(FATAL_ERROR "Expected exit ${expected}, got ${status} for ${ARGN}: ${err}${reply}")
    endif()
    set(rc "${status}" PARENT_SCOPE)
    set(out "${reply}" PARENT_SCOPE)
    set(err "${err}" PARENT_SCOPE)
endfunction()
function(expect cond_text)
    if(NOT (${ARGN}))
        message(FATAL_ERROR "${cond_text}")
    endif()
endfunction()
function(write_unix file text)  # the same bytes on every platform
    file(CONFIGURE OUTPUT "${file}" CONTENT "${text}" @ONLY NEWLINE_STYLE UNIX)
endfunction()
function(ask var brief sheet name)  # the user text of one request
    run(0 factory prompt --sheet ${sheet} --brief "${brief}" --out-dir "${DIR}/${name}" ${ARGN})
    file(READ "${DIR}/${name}/user.txt" text)
    set(${var} "${text}" PARENT_SCOPE)
endfunction()
set(funk_sheet funk-harness-used-001-200@1)
set(metal_sheet industrial-harness-1212@1)

# ---- part 1: the number is in the request ----
set(line88 "Tempo: 88 bpm (felt). Write TEMPO 132 (each beat is a dotted quarter: the felt 88 times 1.5)\nMetre: ")
foreach(metre 6/8 12/8)
    string(REPLACE "/" "" m "${metre}")
    run(0 factory brief --profile funk --seed 7 --tempo 88 --metre ${metre} --out "${DIR}/f${m}.json")
    run(0 factory brief --profile industrial_metal --seed 7 --tempo 88 --metre ${metre} --out "${DIR}/i${m}.json")
    file(READ "${DIR}/f${m}.json" brief)
    string(JSON version ERROR_VARIABLE none GET "${brief}" tempo_text)
    expect("tempo_text of a ${metre} brief: ${brief}" version STREQUAL "2")
    ask(funk "${DIR}/f${m}.json" ${funk_sheet} "pf${m}")
    ask(metal "${DIR}/i${m}.json" ${metal_sheet} "pi${m}")
    ask(fresh "${DIR}/f${m}.json" funk-chart3@1 "pn${m}")
    foreach(kind funk metal fresh)
        string(FIND "${${kind}}" "${line88}${metre}\n" at)
        expect("${kind} request in ${metre} does not name TEMPO 132" at GREATER_EQUAL 0)
    endforeach()
    # A sheet that counts the metre says the same number there.
    string(REGEX MATCHALL "Write TEMPO [0-9]+" told "${fresh}")
    list(REMOVE_DUPLICATES told)
    expect("two numbers in one request: ${told}" told STREQUAL "Write TEMPO 132")
endforeach()
run(0 factory brief --profile funk --seed 7 --tempo 101 --metre 12/8 --out "${DIR}/odd.json")
ask(odd "${DIR}/odd.json" ${funk_sheet} podd)
expect("101 times 1.5 is written as 152" odd MATCHES "Write TEMPO 152 ")
# 9/8 cannot be asked for: refused before any request exists.
run(5 factory brief --profile funk --seed 7 --tempo 88 --metre 9/8)
expect("9/8: ${err}" err MATCHES "metre: '9/8' is not one of")

# ---- part 2: everything already made keeps its bytes ----
# recorded: brief file and request of 4/4 and 3/4, for both harness sheets
set(recorded
    "funk|4/4|d68a47e8c4d9ddc70a64e20fb67c6ce568eefd2073158eb64fab85ef0aba64bb|e1f03a0f122114f12acd4a8d68f7d30344c0e397e5cc8ede1db3ed2b1f32fb57"
    "funk|3/4|da79b4c80c3cc249af2f52d532512acec29a259b2f20509ee94e54367c95678e|ee8660aab8c657a098780c752fc1303b90651e2aa65ca2e945ff912289d1e6aa"
    "industrial_metal|4/4|eab3d4255e5d1b43439681ba69ebbf0b71b8aadaf7fd1ed9085024849ac90bd9|2009a230fc61a44cf09db88d0e0684c657c456f58424c0d0bccdc6511302c4f9"
    "industrial_metal|3/4|25be8e618cb6e422d6a0794069373b74ce51e89f820a94febcc32f6e0eceb4c8|d9a98077d92cf71bb4b1049dee0e92d2874fb981476fd0fd57ad35f4e51c4804")
foreach(row IN LISTS recorded)
    string(REPLACE "|" ";" row "${row}")
    list(GET row 0 profile)
    list(GET row 1 metre)
    list(GET row 2 want_brief)
    list(GET row 3 want_request)
    string(REPLACE "/" "" m "${profile}${metre}")
    set(sheet ${funk_sheet})
    if(profile STREQUAL "industrial_metal")
        set(sheet ${metal_sheet})
    endif()
    run(0 factory brief --profile ${profile} --seed 7 --tempo 88 --metre ${metre} --out "${DIR}/${m}.json")
    ask(text "${DIR}/${m}.json" ${sheet} "k${m}")
    file(SHA256 "${DIR}/k${m}/user.txt" got_request)
    file(READ "${DIR}/${m}.json" brief)
    string(REPLACE "\r\n" "\n" brief "${brief}")
    string(SHA256 got_brief "${brief}")
    expect("${profile} ${metre}: the brief changed (${got_brief})" got_brief STREQUAL want_brief)
    expect("${profile} ${metre}: the request changed (${got_request})" got_request STREQUAL want_request)
endforeach()

# recorded: this table imported with a build from before MG-4204 (4/4, 3/4 and 12/8 at a felt 88)
set(old_pool [=[
{
 "briefs": [
  {
   "derived": [],
   "ending": "A fade.",
   "family": "any family",
   "form": {
    "density": "medium",
    "sections": [],
    "text": "Medium density: intro 4, groove 8, out 4"
   },
   "front_lanes": [
    "BASS",
    "CLAV"
   ],
   "hook": {
    "lane": "",
    "notes": [],
    "text": "Clav plays A3 C4 E4 then rests",
    "top": ""
   },
   "metre": "4/4",
   "number": 1,
   "origin": "imported",
   "profile": "funk@1",
   "riff_grid": "X..g .o.. x..X ..g.",
   "scale": {
    "mode": "dorian",
    "tonic": "A"
   },
   "schema": "mg.factory.brief/1",
   "seed": "0",
   "sha256": "6def272cefad8b02e998c975c06825d3d8755ace457e346b291158816befca78",
   "surprise": "A stop.",
   "swing": 56,
   "tempo": 100,
   "title": "Test Row One"
  },
  {
   "derived": [],
   "ending": "A hit.",
   "family": "other family",
   "form": {
    "density": "sparse",
    "sections": [],
    "text": "Sparse density: intro 2, vamp 8"
   },
   "front_lanes": [
    "KICK",
    "BASS"
   ],
   "hook": {
    "lane": "",
    "notes": [],
    "text": "Bass plays D2 F2 A2",
    "top": ""
   },
   "metre": "3/4",
   "number": 2,
   "origin": "imported",
   "profile": "funk@1",
   "riff_grid": "X... ..x. x...",
   "scale": {
    "mode": "dorian",
    "tonic": "D"
   },
   "schema": "mg.factory.brief/1",
   "seed": "0",
   "sha256": "b2ede530f2a6eb6b39f8ba91d397aaaf4b14f0111b59733e599c4224a63c8152",
   "surprise": "A break.",
   "swing": 50,
   "tempo": 96,
   "title": "Test Row Two"
  },
  {
   "derived": [],
   "ending": "A last hit.",
   "family": "other family",
   "form": {
    "density": "sparse",
    "sections": [],
    "text": "Sparse density: intro 2, vamp 8"
   },
   "front_lanes": [
    "KICK",
    "SNARE",
    "BASS"
   ],
   "hook": {
    "lane": "",
    "notes": [],
    "text": "Bass plays E2 G2 B2",
    "top": ""
   },
   "metre": "12/8",
   "number": 3,
   "origin": "imported",
   "profile": "funk@1",
   "riff_grid": "X.....x..... o.....X.....",
   "scale": {
    "mode": "minor",
    "tonic": "E"
   },
   "schema": "mg.factory.brief/1",
   "seed": "0",
   "sha256": "f82f130c96d3641039d47262702dfc51b923de491f882f6de092e83248c667c3",
   "surprise": "A long break.",
   "swing": 50,
   "tempo": 88,
   "title": "Test Row Three"
  }
 ],
 "count": 3,
 "profile": "funk@1",
 "schema": "mg.factory.pool/1",
 "seed": "0",
 "sha256": "defe208c32d932b11555b7ef8d9e03a176ca2f95cf14855bc987ad580836421c"
}
]=])
write_unix("${DIR}/old.json" "${old_pool}")
run(0 factory check-pool "${DIR}/old.json")
set(tab "\t")
set(tsv "number${tab}title${tab}tempo${tab}metre${tab}tuning${tab}scale${tab}family${tab}front_lanes${tab}riff_grid${tab}hook${tab}form${tab}surprise${tab}ending\n")
string(APPEND tsv "001${tab}Test Row One${tab}100${tab}4/4${tab}swing 56 (SWING 56)${tab}A dorian${tab}any family${tab}08+13${tab}X..g .o.. x..X ..g.${tab}Clav plays A3 C4 E4 then rests${tab}Medium density: intro 4, groove 8, out 4${tab}A stop.${tab}A fade.\n")
string(APPEND tsv "002${tab}Test Row Two${tab}96${tab}3/4${tab}straight (SWING 50)${tab}D dorian${tab}other family${tab}01+08${tab}X... ..x. x...${tab}Bass plays D2 F2 A2${tab}Sparse density: intro 2, vamp 8${tab}A break.${tab}A hit.\n")
string(APPEND tsv "003${tab}Test Row Three${tab}88${tab}12/8${tab}compound (SWING 50)${tab}E minor${tab}other family${tab}01+02+08${tab}X.....x..... o.....X.....${tab}Bass plays E2 G2 B2${tab}Sparse density: intro 2, vamp 8${tab}A long break.${tab}A last hit.\n")
file(WRITE "${DIR}/in.tsv" "${tsv}")
run(0 factory import "${DIR}/in.tsv" --profile funk --out "${DIR}/new.json")
run(0 factory check-pool "${DIR}/new.json")
file(READ "${DIR}/new.json" new_pool)
foreach(i 0 1)
    string(JSON a GET "${old_pool}" briefs ${i} sha256)
    string(JSON b GET "${new_pool}" briefs ${i} sha256)
    expect("brief ${i} is not compound and changed" a STREQUAL b)
endforeach()

run(0 factory sheets --show ${funk_sheet})
string(JSON sheet_sha GET "${out}" sha256)
set(cli_arm "\"schema\":\"mg.factory.arm/1\",\"route\":\"cli\",\"model\":\"some-model\",\"cli_version\":\"1.0.0\"")
file(WRITE "${DIR}/arm-create.json" "{${cli_arm}}")
file(WRITE "${DIR}/arm-sheet.json" "{${cli_arm},\"sheet\":\"${funk_sheet}\",\"sheet_sha256\":\"${sheet_sha}\"}")
# recorded: the plan hash over the old pool and the request hashes of its three cells
set(plan_create 73018ae8f704cb178c7ebb1d89e42b03968c66505540bf1230399c5f70b8ff9b)
set(cells_create c3e5276119c39819fcc19401d8a279d6810f73819e2ae137c8835ae76ae93605
                 cdf017690601c853dcb8602cfa028297eebc11323e6f74e2b20fda075b969a77
                 84d1de080d4920cf13c65f17a10568dfb188059e2445e2b6f66b206a0f45529b)
set(plan_sheet c8296324b1252bd7e05d2f443c46f9008576a3cbafd3907471feca4d517fcf4d)
set(cells_sheet 4affec5d969656e4014ad7262d1a50c846240b0d53b83df0f36fae9618ee7724
                1564d9f3674f047231d7f3b636916d30ba8f1054f13e49ac473416c45484ad24
                fc233c53020f2d7d38b0933fa76797c156b73286b5f151eda6845affdd688c1f)
foreach(kind create sheet)
    run(0 factory plan --arm "${DIR}/arm-${kind}.json" --pool "${DIR}/old.json" --run "${DIR}/old-${kind}")
    expect("the plan over the old pool changed (${kind}): ${out}" out MATCHES "plan sha256 ${plan_${kind}}\n")
    expect("no note on the old text (${kind}): ${out}" out MATCHES "note: 1 brief in 6/8, 9/8 or 12/8 gives only the felt tempo. make or import the pool again")
    foreach(i 0 1 2)
        math(EXPR n "${i} + 1")
        list(GET cells_${kind} ${i} want)
        file(SHA256 "${DIR}/old-${kind}/cells/00${n}/request.txt" got)
        expect("old pool, cell ${n} (${kind}): the request changed" got STREQUAL want)
    endforeach()
    # The planted fault is today's request: a felt tempo and no number.
    file(READ "${DIR}/old-${kind}/cells/003/request.txt" old_text)
    expect("the old request names a number" old_text MATCHES "Tempo: 88 bpm \\(felt\\)\nMetre: 12/8" AND NOT old_text MATCHES "Write TEMPO")
    run(0 factory consent --run "${DIR}/old-${kind}" --plan-sha256 ${plan_${kind}})

    run(0 factory plan --arm "${DIR}/arm-${kind}.json" --pool "${DIR}/new.json" --run "${DIR}/new-${kind}")
    expect("a note on a new pool: ${out}" NOT out MATCHES "note: [0-9]+ brief")
    expect("the new text kept the old plan hash" NOT out MATCHES "plan sha256 ${plan_${kind}}")
    foreach(n 1 2)
        file(SHA256 "${DIR}/old-${kind}/cells/00${n}/request.txt" a)
        file(SHA256 "${DIR}/new-${kind}/cells/00${n}/request.txt" b)
        expect("cell ${n} is not compound and changed (${kind})" a STREQUAL b)
    endforeach()
    file(READ "${DIR}/new-${kind}/cells/003/request.txt" new_text)
    string(REPLACE " (felt). Write TEMPO 132 (each beat is a dotted quarter: the felt 88 times 1.5)" " (felt)" back "${new_text}")
    expect("the new request differs in more than the tempo line" NOT new_text STREQUAL old_text AND back STREQUAL old_text)
    # The old approval does not cover the new text, and the old run folder does not take the new pool.
    run(2 factory consent --run "${DIR}/new-${kind}" --plan-sha256 ${plan_${kind}})
    expect("old approval: ${err}" err MATCHES "consent.mismatch" AND NOT EXISTS "${DIR}/new-${kind}/consent.json")
    run(2 factory plan --arm "${DIR}/arm-${kind}.json" --pool "${DIR}/new.json" --run "${DIR}/old-${kind}")
    expect("another pool in the old folder: ${err}" err MATCHES "factory.mixed")
endforeach()
# An approved plan over the old pool still runs to its end (mock route), with the old bytes.
file(WRITE "${DIR}/mock.json" "{\"schema\":\"mg.factory.mock/1\",\"default\":{\"text\":\"SONG \\\"x\\\"\\nEND OF SONG\\n\"}}")
file(WRITE "${DIR}/arm-mock.json" "{\"schema\":\"mg.factory.arm/1\",\"route\":\"mock\",\"model\":\"mock-model\",\"mock\":\"mock.json\"}")
run(0 factory plan --arm "${DIR}/arm-mock.json" --pool "${DIR}/old.json" --run "${DIR}/mock-run")
string(REGEX MATCH "plan sha256 ([0-9a-f]+)" _ "${out}")
run(0 factory consent --run "${DIR}/mock-run" --plan-sha256 ${CMAKE_MATCH_1})
run(0 factory run --arm "${DIR}/arm-mock.json" --pool "${DIR}/old.json" --run "${DIR}/mock-run")
expect("the approved old plan did not run: ${out}" out MATCHES "\\(sends 3\\)")
file(SHA256 "${DIR}/mock-run/cells/003/request.txt" got)
list(GET cells_create 2 want)
expect("the run sent other bytes" got STREQUAL want)
# X1 gives what the old harness sent, also from a brief with the new text.
string(REGEX MATCH "Every field below is binding.*Ending: [^\n]*" sent "${old_text}")
string(SHA256 sent_sha "${sent}")
run(0 factory prompt --sheet ${funk_sheet} --brief "${DIR}/new.json" --number 3 --x1-brief-sha256 ${sent_sha} --out-dir "${DIR}/x1")
file(READ "${DIR}/x1/user.txt" x1)
expect("X1 has the new text" x1 MATCHES "Tempo: 88 bpm \\(felt\\)\nMetre: 12/8" AND NOT x1 MATCHES "Write TEMPO 132")
# A pool that claims the text wrongly is refused by name.
string(JSON planted SET "${old_pool}" briefs 0 tempo_text 2)
file(WRITE "${DIR}/claim44.json" "${planted}")
run(5 factory check-pool "${DIR}/claim44.json")
expect("2 on a 4/4 brief: ${out}" out MATCHES "brief 1: factory.pool_range: tempo_text: 2 is for a compound metre, not for 4/4")
foreach(value 1 3 "\"2\"")
    string(JSON planted SET "${new_pool}" briefs 2 tempo_text "${value}")
    file(WRITE "${DIR}/claim.json" "${planted}")
    run(5 factory check-pool "${DIR}/claim.json")
    expect("tempo_text ${value}: ${out}" out MATCHES "brief 3: factory.pool_range: tempo_text: only 2 is accepted")
endforeach()

# ---- part 3: the remark ----
set(h64 "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa")
file(WRITE "${DIR}/header.json" "{\"schema\":\"mg.factory.song/1\",\"run_id\":\"run-tempo\",\"cell\":1,\"purpose\":\"dev\",\"mock\":true,
\"build\":{\"version\":\"0.0.0-test\",\"commit\":\"0000000\"},\"brief\":{\"sha256\":\"${h64}\",\"seed\":\"7\"},
\"prompt\":{\"schema\":\"mg.factory.prompt/1\",\"sha256\":\"${h64}\"},
\"arm\":{\"label\":\"api dev\",\"route\":\"api\",\"model\":\"test-model\",\"effort\":\"default\",\"tools\":\"none\"},
\"api\":{\"model_id\":\"test-model\",\"key_label\":\"dev\"},\"consent\":\"consent-dev\"}")
set(felt128 "CHART 3
SONG \"Test Shuffle\"
TEMPO 88
METRE 12/8
KEY E F# G A B C D
PAT low BASS
G X..x.. X..... X..x.. x..... : E2
PAT drums KIT
kick  X..... ...... X..... ......
snare ...... X..... ...... X.....
SECTION \"Groove\" bars=4
CHORDS 1-4 Em7
1-4 low, drums
END OF SONG
")
string(REPLACE "TEMPO 88" "TEMPO 132" right128 "${felt128}")
set(felt44 "CHART 3
SONG \"Test Groove\"
TEMPO 88
METRE 4/4
KEY E F# G A B C D
PAT low BASS
G X..x ..x. X... x.x. : E2
PAT drums KIT
kick  X... ..X. X... ....
snare .... X... .... X...
SECTION \"Groove\" bars=4
CHORDS 1-4 Em7
1-4 low, drums
END OF SONG
")
# post NAME CHART REQUEST(or none): one reply in its own folder with request.txt beside it.
function(post name chart request)
    file(MAKE_DIRECTORY "${DIR}/in-${name}")
    file(WRITE "${DIR}/in-${name}/reply.txt" "${chart}")
    if(NOT request STREQUAL "none")
        file(COPY_FILE "${request}" "${DIR}/in-${name}/request.txt")
    endif()
    run(0 factory record init "${DIR}/songs/${name}" --header "${DIR}/header.json")
    run("0|5" factory post "${DIR}/in-${name}/reply.txt" --dialect funk --song "${DIR}/songs/${name}" --number 001 ${ARGN})
    file(READ "${DIR}/songs/${name}/attempt-1/post.json" record)
    string(JSON built GET "${record}" built)
    expect("${name} was not built: ${record}" built STREQUAL "ON")
    set(rc "${rc}" PARENT_SCOPE)
    set(out "${out}" PARENT_SCOPE)
    set(record "${record}" PARENT_SCOPE)
endfunction()
set(new128 "${DIR}/new-sheet/cells/003/request.txt")
set(old128 "${DIR}/old-create/cells/003/request.txt")
set(remark "remark factory.tempo.felt: the song starts at TEMPO 88, the felt tempo asked for; in 12/8 the felt 88 is written as TEMPO 132\n")
post(plain "${felt128}" none)
expect("a remark without a request: ${out}${record}" NOT out MATCHES "factory.tempo.felt" AND NOT record MATCHES "\"remarks\"")
set(plain_rc "${rc}")
set(plain_record "${record}")
foreach(kind new old)
    post(felt-${kind} "${felt128}" "${${kind}128}")
    string(FIND "${out}" "${remark}" at)
    expect("no remark line (${kind} request): ${out}" at GREATER_EQUAL 0)
    string(JSON n LENGTH "${record}" remarks)
    string(JSON felt GET "${record}" remarks 0 felt)
    string(JSON want GET "${record}" remarks 0 expected)
    string(JSON metre GET "${record}" remarks 0 metre)
    string(JSON sha GET "${record}" remarks 0 request_sha256)
    file(SHA256 "${${kind}128}" request_sha)
    expect("remark: ${record}" n EQUAL 1 AND felt EQUAL 88 AND want EQUAL 132 AND metre STREQUAL "12/8" AND sha STREQUAL request_sha)
    # Nothing else changed: the record without its remark is the record of the post without a request.
    string(JSON rest REMOVE "${record}" remarks)
    string(JSON same EQUAL "${rest}" "${plain_record}")
    expect("the remark changed more than itself: ${record}" same AND rc EQUAL plain_rc)
    foreach(f song.mid chart.mgchart)
        file(SHA256 "${DIR}/songs/felt-${kind}/attempt-1/${f}" a)
        file(SHA256 "${DIR}/songs/plain/attempt-1/${f}" b)
        expect("${f} differs with a remark" a STREQUAL b)
    endforeach()
    run(0 factory record check "${DIR}/songs/felt-${kind}")
endforeach()
# No remark: the right number, a 4/4 chart (triplets at the felt number are right), a 4/4 request.
file(WRITE "${DIR}/r44.txt" "Every field below is binding.\nTitle: T\nTempo: 88 bpm (felt)\nMetre: 4/4\n")
file(WRITE "${DIR}/two.txt" "Tempo: 88 bpm (felt)\nMetre: 12/8\nTempo: 90 bpm (felt)\nMetre: 12/8\n")
post(right "${right128}" "${new128}")
expect("right number: ${out}" NOT record MATCHES "\"remarks\"")
post(triplets "${felt44}" "${new128}")
expect("4/4 chart: ${out}" NOT record MATCHES "\"remarks\"")
post(asked44 "${felt44}" "${DIR}/r44.txt")
expect("4/4 asked: ${out}" NOT record MATCHES "\"remarks\"")
post(two "${felt128}" "${DIR}/two.txt")
expect("two different askings: ${out}" NOT record MATCHES "\"remarks\"")
# The pinned prompt comes first; --json prints the record with the remark.
post(pinned "${felt128}" "${DIR}/r44.txt" --pin "prompt=${old128}" --json)
expect("pinned prompt: ${out}" out MATCHES "\"remarks\"" AND out MATCHES "factory.tempo.felt")
# A runner's folder: cells/NNN/attempt-K/reply.txt with the request one folder up.
file(MAKE_DIRECTORY "${DIR}/cell/attempt-1")
file(WRITE "${DIR}/cell/attempt-1/reply.txt" "${felt128}")
file(COPY_FILE "${new128}" "${DIR}/cell/request.txt")
run(0 factory record init "${DIR}/songs/cell" --header "${DIR}/header.json")
run("0|5" factory post "${DIR}/cell/attempt-1/reply.txt" --dialect funk --song "${DIR}/songs/cell")
expect("run folder: ${out}" out MATCHES "remark factory.tempo.felt")

# Proved again: "with" has the remark; "before" is an archive from before the change: its pinned request asks for 12/8 and
# its record says nothing. A re-proof that reads the request again would add the remark and hold the old song (the planted
# fault: `o.asked` left unset in reproveSong). "changed" has a remark that its MIDI does not bear out and must be held,
# which shows that the comparison sees remarks at all.
function(edit_archive name from to)  # change post.json and log the change, so that the song's record checks clean
    set(dir "${DIR}/songs/${name}")
    file(READ "${dir}/attempt-1/post.json" text)
    string(REGEX REPLACE "${from}" "${to}" edited "${text}")
    expect("${name}: nothing to edit in ${text}" NOT edited STREQUAL text)
    write_unix("${dir}/attempt-1/post.json" "${edited}")
    run(0 factory record event "${dir}" --kind hand_edit --author-kind person --author test --reason "an older record" --file attempt-1/post.json)
    run(0 factory record check "${dir}")
    set(edited "${edited}" PARENT_SCOPE)
endfunction()
foreach(name before changed)
    post(${name} "${felt128}" "${DIR}/r44.txt" --pin "prompt=${old128}")
    expect("${name}: no remark to edit: ${record}" record MATCHES "factory.tempo.felt")
endforeach()
edit_archive(changed "\"felt\": ?88" "\"felt\": 90")
edit_archive(before "\"remarks\": ?\\[[^]]*\\],[ \r\n]*" "")
string(JSON pin GET "${edited}" inputs "pin:prompt")
file(SHA256 "${old128}" pin_sha)
expect("the older record: ${edited}" NOT edited MATCHES "remarks" AND pin STREQUAL pin_sha)
set(pins "\"pins\":{\"prompt\":\"old-create/cells/003/request.txt\"}")
file(WRITE "${DIR}/plan.json" "{\"schema\":\"mg.factory.reprove.plan/1\",\"items\":[
 {\"id\":\"with\",\"kind\":\"song\",\"dir\":\"songs/pinned\",${pins}},
 {\"id\":\"before\",\"kind\":\"song\",\"dir\":\"songs/before\",${pins}},
 {\"id\":\"changed\",\"kind\":\"song\",\"dir\":\"songs/changed\",${pins}}]}")
run(5 factory reprove --plan "${DIR}/plan.json" --out "${DIR}/reproved" --json)
foreach(i 0 1)
    string(JSON id GET "${out}" results ${i} item)
    string(JSON state GET "${out}" results ${i} state)
    expect("re-proof of '${id}': ${out}" state STREQUAL "reproved")
endforeach()
string(JSON state GET "${out}" results 2 state)
string(JSON code GET "${out}" results 2 codes 0 code)
expect("re-proof of 'changed': ${out}" state STREQUAL "quarantined" AND code STREQUAL "reprove.decision_differs")
message(STATUS "cli.factory_compound_tempo: OK")
