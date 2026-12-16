# MG-1523: export --format-0 adds the song as a one-track MIDI file; without it the bundle stays as it is.
# cmake -DCLI=<midigenesis> -DORACLE=<mg_oracle_smf> -DWORK=<dir> -P export_format0.cmake
cmake_minimum_required(VERSION 3.25)
set(PS_TEST export_format0)
include("${CMAKE_CURRENT_LIST_DIR}/production_song.cmake")
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
ps_track(_lead 10 Lead lead 0 4 false "[1,0,960,60,90,0,false,\"\"],[2,960,480,64,90,0,false,\"\"]" "[0,1,11,90]")
ps_track(_bass 11 Bass bass 1 33 false "[3,0,1920,36,90,0,false,\"\"]" "")
ps_project("${WORK}/song.mgproj" 2 "" "${_lead},${_bass}")
file(SHA256 "${WORK}/song.mgproj" _before)

macro(export_to dir song)
    execute_process(COMMAND "${CLI}" export "${WORK}/${song}.mgproj" --dir "${WORK}/${dir}" --name song --no-audio ${ARGN}
                    RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
endmacro()
export_to(plain song)
ps_check("plain: exit ${_rc}: ${_err}" _rc EQUAL 0)
export_to(one song --format-0)
ps_check("one track: exit ${_rc}: ${_err}" _rc EQUAL 0)
ps_check("the plain bundle has the extra file" NOT EXISTS "${WORK}/plain/song/full_composition_format0.mid")

# Every file of the plain bundle is the same; only the list of files differs.
ps_tree(_plain "${WORK}/plain/song")
ps_tree(_one "${WORK}/one/song")
list(FILTER _plain EXCLUDE REGEX "^manifest\\.json=")
list(FILTER _one EXCLUDE REGEX "^(manifest\\.json|full_composition_format0\\.mid)=")
ps_check("another file of the bundle changed: ${_plain} / ${_one}" _plain STREQUAL _one)
file(SHA256 "${WORK}/one/song/full_composition_format0.mid" _hash)
file(READ "${WORK}/one/song/manifest.json" _manifest)
string(FIND "${_manifest}" "${_hash}" _at)
ps_check("the manifest does not list the file with its hash" _at GREATER 0)
# The manifests are the same, too, apart from the line of the added file.
file(READ "${WORK}/plain/song/manifest.json" _plain_manifest)
string(JSON _without ERROR_VARIABLE _err REMOVE "${_manifest}" files full_composition_format0.mid)
string(JSON _same ERROR_VARIABLE _err EQUAL "${_without}" "${_plain_manifest}")
ps_check("the manifest differs in more than the added file: ${_err}" _same)

# The header bytes: format 0, one track; the same resolution as the usual file.
file(READ "${WORK}/one/song/full_composition_format0.mid" _hex LIMIT 14 HEX)
file(READ "${WORK}/one/song/full_composition.mid" _usual LIMIT 14 HEX)
string(SUBSTRING "${_hex}" 16 8 _kind)
ps_check("format and track count: ${_kind}" _kind STREQUAL "00000001")
string(SUBSTRING "${_hex}" 24 4 _ppq)
string(SUBSTRING "${_usual}" 24 4 _usual)
ps_check("the resolution differs" _ppq STREQUAL _usual)

# The same events, read by the independent reader; part names, end markers and the number of the track aside.
foreach(_file full_composition full_composition_format0)
    ps_events(_events "${ORACLE}" "${WORK}/one/song/${_file}.mid")
    list(FILTER _events EXCLUDE REGEX "kind=meta type=47")
    list(FILTER _events EXCLUDE REGEX "^t=[1-9][0-9]* .*kind=meta type=3 ")
    list(TRANSFORM _events REPLACE "^t=[0-9]+ " "")
    list(SORT _events)
    set(_${_file} "${_events}")
endforeach()
ps_check("the events differ: ${_full_composition} / ${_full_composition_format0}" _full_composition STREQUAL _full_composition_format0)

# A note inside a longer note of the same key and channel in another track: refused, nothing is left.
ps_track(_low 12 Low bass 1 33 false "[4,480,480,36,70,0,false,\"\"]" "")
ps_project("${WORK}/nested.mgproj" 2 "" "${_bass},${_low}")
export_to(nested nested --format-0)
ps_check("nested: exit ${_rc}: ${_err}" _rc EQUAL 6 AND _err MATCHES "midi\\.format0_overlap" AND _err MATCHES "'Bass' and 'Low'")
ps_check("nested: the refused export left its folder behind" NOT EXISTS "${WORK}/nested")
export_to(nested nested)
ps_check("nested without the option: exit ${_rc}: ${_err}" _rc EQUAL 0)
file(SHA256 "${WORK}/song.mgproj" _after)
ps_check("the song file changed" _before STREQUAL _after)
message("export_format0: OK")
