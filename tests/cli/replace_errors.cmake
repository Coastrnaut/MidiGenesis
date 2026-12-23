# MG-3751 and MG-4142: chart-replace refusals name the field or note position and its line in the request file (FINDINGS F#8
# a-c on the planted funk chart), and the request example of `chart-replace --help` runs once filled from chart-extract.
cmake_minimum_required(VERSION 3.25)
file(REMOVE_RECURSE "${DIR}")
file(MAKE_DIRECTORY "${DIR}")
function(run expected)
    execute_process(COMMAND "${EXE}" ${ARGN} RESULT_VARIABLE status OUTPUT_VARIABLE reply ERROR_VARIABLE err)
    if(NOT status STREQUAL "${expected}")
        message(FATAL_ERROR "midigenesis ${ARGN}: expected ${expected}, got ${status}\n${reply}\n${err}")
    endif()
    set(out "${reply}" PARENT_SCOPE)
    set(err "${err}" PARENT_SCOPE)
endfunction()
function(expect text pattern)
    if(NOT err MATCHES "${pattern}")
        message(FATAL_ERROR "${text}: expected /${pattern}/ in: ${err}")
    endif()
endfunction()
file(SHA256 "${FIXTURE}" sha)
set(head "{\n  \"schema\": \"mg.chart.replace/1\",\n  \"dialect\": \"funk\",\n")

# (a) a source field: exit 2, the field and its line, and what to do.
file(WRITE "${DIR}/a.json" "${head}  \"source\": \"x\",\n  \"source_sha256\": \"${sha}\",\n  \"lanes\": [{\"lane\": \"BASS\", \"notes\": []}]\n}\n")
run(2 chart-replace "${DIR}/a.json" --base "${FIXTURE}" --out "${DIR}/a.mgchart")
expect("(a)" "a\\.json line 4: source: remove it from the request; --base supplies the parent chart")

# (b) no source_sha256: exit 5, says missing and gives the parent's SHA-256.
file(WRITE "${DIR}/b.json" "${head}  \"lanes\": [{\"lane\": \"BASS\", \"notes\": [{\"start\": 0, \"duration\": 60, \"pitch\": 40, \"velocity\": 90}]}]\n}\n")
run(5 chart-replace "${DIR}/b.json" --base "${FIXTURE}" --out "${DIR}/b.mgchart")
expect("(b)" "\\[chart\\.replace\\.stale\\] source_sha256: missing; set it to the SHA-256 of the parent chart: ${sha}")
# a stale value names the line too
file(WRITE "${DIR}/b2.json" "${head}  \"source_sha256\": \"stale\",\n  \"lanes\": [{\"lane\": \"BASS\", \"notes\": []}]\n}\n")
run(5 chart-replace "${DIR}/b2.json" --base "${FIXTURE}" --out "${DIR}/b2.mgchart")
expect("(b) stale" "b2\\.json line 4: \\[chart\\.replace\\.stale\\] source_sha256: the parent bytes \\(${sha}\\) differ from source_sha256 \\(stale\\)")

# (c) a parent crossing note (BASS 7575+108 pitch 31 velocity 90) sent with another velocity: position, line, what to send.
file(WRITE "${DIR}/c.json" "${head}  \"source_sha256\": \"${sha}\",\n  \"lanes\": [{\"lane\": \"BASS\", \"notes\": [\n    {\"start\": 0, \"duration\": 60, \"pitch\": 40, \"velocity\": 90},\n    {\"start\": 7575, \"duration\": 108, \"pitch\": 31, \"velocity\": 92}\n  ]}]\n}\n")
run(5 chart-replace "${DIR}/c.json" --base "${FIXTURE}" --out "${DIR}/c.mgchart")
expect("(c) changed" "c\\.json line 7: \\[chart\\.replace\\.crossing\\] lanes\\[0\\]\\.notes\\[1\\]: BASS pitch 31 at absolute ticks \\[7575, 7683\\) velocity 92 crosses a section boundary")
expect("(c) changed hint" "sent unchanged \\(start, duration, pitch, velocity\\); the parent's unmatched crossing notes: [^\n]*\\{\"start\":7575,\"duration\":108,\"pitch\":31,\"velocity\":90\\}")
# (c) a parent crossing note left out: the entry, its line and the note to send.
file(WRITE "${DIR}/d.json" "${head}  \"source_sha256\": \"${sha}\",\n  \"lanes\": [{\"lane\": \"BASS\", \"notes\": [\n    {\"start\": 0, \"duration\": 60, \"pitch\": 40, \"velocity\": 90}\n  ]}]\n}\n")
run(5 chart-replace "${DIR}/d.json" --base "${FIXTURE}" --out "${DIR}/d.mgchart")
expect("(c) missing" "d\\.json line 5: \\[chart\\.replace\\.crossing\\] lanes\\[0\\]\\.notes: The parent's crossing note BASS pitch [0-9]+ at absolute ticks [^\n]* is missing; send it unchanged: \\{\"start\":[0-9]+,\"duration\":[0-9]+,\"pitch\":[0-9]+,\"velocity\":[0-9]+\\}")
foreach(name a b b2 c d)
    if(EXISTS "${DIR}/${name}.mgchart")
        message(FATAL_ERROR "a refused request wrote ${name}.mgchart")
    endif()
endforeach()

# MG-4142: a malformed entry names its field, the entry and the request line, exit 5 (not "Unknown lane", not 2).
set(note "{\"start\": 0, \"duration\": 60, \"pitch\": 40, \"velocity\": 90}")
set(top "${head}  \"source_sha256\": \"${sha}\",\n")
# field(NAME LIST ENTRY-TEXT PATTERN): writes a request whose LIST (lanes or scopes) holds ENTRY-TEXT starting on line 6.
function(field name list entry pattern)
    file(WRITE "${DIR}/${name}.json" "${top}  \"${list}\": [\n${entry}\n  ]\n}\n")
    run(5 chart-replace "${DIR}/${name}.json" --base "${FIXTURE}" --out "${DIR}/${name}.mgchart")
    expect("MG-4142 (${name})" "${name}\\.json line [0-9]+: \\[chart\\.replace\\.field\\] ${pattern}")
    if(err MATCHES "Unknown lane")  # planted: the message before MG-4142
        message(FATAL_ERROR "MG-4142 (${name}): still the unknown-lane message: ${err}")
    endif()
    if(EXISTS "${DIR}/${name}.mgchart")
        message(FATAL_ERROR "MG-4142 (${name}): a refused request wrote its --out")
    endif()
    set(err "${err}" PARENT_SCOPE)
endfunction()
field(e scopes "    {\"lane\": \"BASS\", \"notes\": [${note}]}" "scopes\\[0\\]: the field section is missing")
expect("MG-4142 (e) line" "e\\.json line 6: ")
field(f lanes "    {\"lane\": \"BASS\", \"section\": 3, \"notes\": [${note}]}"
      "lanes\\[0\\]\\.section: a lanes entry replaces the whole lane and has no section")
field(g lanes "    {\n      \"lane\": \"BASS\",\n      \"velocity\": 90,\n      \"notes\": [${note}]\n    }"
      "lanes\\[0\\]\\.velocity: unexpected field")
expect("MG-4142 (g) line" "g\\.json line 8: ")
field(h lanes "    {\"lane\": \"BASS\"}" "lanes\\[0\\]: the field notes is missing")
field(i lanes "    7" "lanes\\[0\\]: each lanes entry is an object")
expect("MG-4142 (i) line" "i\\.json line 6: ")
field(i2 lanes "    {\"lane\": 7, \"notes\": [${note}]}" "lanes\\[0\\]\\.lane: a lane code string")
field(i3 scopes "    {\"section\": 3, \"notes\": [${note}]}" "scopes\\[0\\]: the field lane is missing")

# MG-4142 AC-2: an unknown lane code in a well-formed entry is still a bad argument (exit 2) in both lists.
file(WRITE "${DIR}/j.json" "${top}  \"lanes\": [{\"lane\": \"NOPE\", \"notes\": [${note}]}]\n}\n")
run(2 chart-replace "${DIR}/j.json" --base "${FIXTURE}" --out "${DIR}/j.mgchart")
expect("MG-4142 (j) lanes" "\\[chart\\.replace\\.lane\\] lanes\\[0\\]: Unknown lane: NOPE")
file(WRITE "${DIR}/j2.json" "${top}  \"scopes\": [{\"lane\": \"NOPE\", \"section\": 3, \"notes\": [${note}]}]\n}\n")
run(2 chart-replace "${DIR}/j2.json" --base "${FIXTURE}" --out "${DIR}/j2.mgchart")
expect("MG-4142 (j) scopes" "\\[chart\\.replace\\.lane\\] scopes\\[0\\]: Unknown lane: NOPE")

# MG-4142 AC-3: the other entry refusals keep their codes and exit 5.
# refuse(NAME LIST-TEXT PATTERN): the request's lanes/scopes part, then the expected refusal.
function(refuse name lists pattern)
    file(WRITE "${DIR}/${name}.json" "${top}${lists}\n}\n")
    run(5 chart-replace "${DIR}/${name}.json" --base "${FIXTURE}" --out "${DIR}/${name}.mgchart")
    expect("MG-4142 (${name})" "${pattern}")
    set(err "${err}" PARENT_SCOPE)
endfunction()
refuse(k1 "  \"lanes\": [{\"lane\": \"BASS\", \"notes\": [{\"start\": 0, \"duration\": 60, \"pitch\": 40}]}]"
       "\\[chart\\.replace\\.note\\] lanes\\[0\\]\\.notes\\[0\\]: BASS: each note is \\{start, duration, pitch, velocity\\}")
refuse(k2 "  \"lanes\": [{\"lane\": \"BASS\", \"notes\": [{\"start\": 0, \"duration\": 60, \"pitch\": 200, \"velocity\": 90}]}]"
       "\\[chart\\.replace\\.note\\] lanes\\[0\\]\\.notes\\[0\\]: BASS: each note is")
refuse(l1 "  \"scopes\": [{\"lane\": \"BASS\", \"section\": 1, \"notes\": [{\"start\": 7680, \"duration\": 60, \"pitch\": 40, \"velocity\": 90}]}]"
       "\\[chart\\.replace\\.note\\] scopes\\[0\\]\\.notes\\[0\\]: BASS pitch 40 at absolute ticks [^\n]* lies outside its range")
refuse(m1 "  \"scopes\": [{\"lane\": \"BASS\", \"section\": 0, \"notes\": [${note}]}]" "\\[chart\\.replace\\.request\\] BASS: section out of range")
refuse(m2 "  \"scopes\": [{\"lane\": \"BASS\", \"section\": 3, \"notes\": [${note}]}, {\"lane\": \"BASS\", \"section\": 3, \"notes\": [${note}]}]"
       "\\[chart\\.replace\\.request\\] BASS: section listed twice")
# (a lane without crossing notes, so the first entry passes and the second is the one refused)
set(kick "{\"start\": 0, \"duration\": 30, \"pitch\": 36, \"velocity\": 90}")
refuse(m3 "  \"lanes\": [{\"lane\": \"KICK\", \"notes\": [${kick}]}, {\"lane\": \"KICK\", \"notes\": [${kick}]}]"
       "\\[chart\\.replace\\.request\\] lanes\\[1\\]: Lane listed twice: KICK")
refuse(m4 "  \"lanes\": [{\"lane\": \"KICK\", \"notes\": [${kick}]}],\n  \"scopes\": [{\"lane\": \"KICK\", \"section\": 3, \"notes\": [${kick}]}]"
       "\\[chart\\.replace\\.request\\] Lane KICK is in both lanes and scopes")

# AC-2: the --help example, filled from chart-extract, runs.
run(0 chart-replace --help)
string(REGEX MATCH "request: ([^\n]*)" line "${out}")
set(example "${CMAKE_MATCH_1}")
if(NOT example MATCHES "SHA" OR NOT example MATCHES "NOTES")
    message(FATAL_ERROR "--help has no request example: ${out}")
endif()
run(0 chart-extract "${FIXTURE}" --dialect funk --section 3 --lane BASS --boundary-policy preserve)
string(JSON fill_sha GET "${out}" request source_sha256)
string(JSON fill_notes GET "${out}" request notes)
string(REPLACE "\"SHA\"" "\"${fill_sha}\"" example "${example}")
string(REPLACE "NOTES" "${fill_notes}" example "${example}")
file(WRITE "${DIR}/example.json" "${example}")
run(0 chart-replace "${DIR}/example.json" --base "${FIXTURE}" --out "${DIR}/example.mgchart")
message(STATUS "replace_errors: OK")
