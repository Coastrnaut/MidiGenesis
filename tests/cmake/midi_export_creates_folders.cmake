# MG-1520: midi-export makes the missing folders of --dir, and a refused export leaves none behind.
# cmake -DCLI=<midigenesis> -DWORK=<dir> -P midi_export_creates_folders.cmake
cmake_minimum_required(VERSION 3.25)
set(PS_TEST midi_export_creates_folders)
include("${CMAKE_CURRENT_LIST_DIR}/production_song.cmake")
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}/have")
ps_track(_lead 10 Lead lead 0 4 false "[1,0,480,60,90,0,false,\"\"]" "")
ps_track(_bass 11 Bass bass 1 33 false "[2,0,960,36,90,0,false,\"\"]" "")
ps_project("${WORK}/song.mgproj" 2 "" "${_lead},${_bass}")
file(SHA256 "${WORK}/song.mgproj" _before)

macro(export_to dir song)
    execute_process(COMMAND "${CLI}" midi-export "${WORK}/${song}" --dir "${dir}" --name song
                    RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
endmacro()

export_to("${WORK}/have" song.mgproj)
ps_check("existing folder: exit ${_rc}: ${_err}" _rc EQUAL 0)
export_to("${WORK}/new/deep" song.mgproj)
ps_check("two missing folders: exit ${_rc}: ${_err}" _rc EQUAL 0)
export_to("${WORK}/new2/" song.mgproj)
ps_check("a missing folder with a trailing separator: exit ${_rc}: ${_err}" _rc EQUAL 0)
ps_tree(_want "${WORK}/have")
ps_check("nothing was exported" _want)
foreach(_dir new/deep new2)
    ps_tree(_got "${WORK}/${_dir}")
    ps_check("${_dir}: the files differ from an export into an existing folder" _got STREQUAL _want)
endforeach()

# A song without notes is refused before a folder is made.
ps_track(_empty 10 Lead lead 0 0 false "" "")
ps_project("${WORK}/empty.mgproj" 2 "" "${_empty}")
export_to("${WORK}/none/deep" empty.mgproj)
ps_check("empty song: exit ${_rc}: ${_err}" _rc EQUAL 5 AND _err MATCHES "production\\.empty")
ps_check("empty song: a folder was left behind" NOT EXISTS "${WORK}/none")

# An unknown articulation map is refused before a folder is made, too.
execute_process(COMMAND "${CLI}" midi-export "${WORK}/song.mgproj" --dir "${WORK}/none/deep" --name song --articulations no-such-map
                RESULT_VARIABLE _rc OUTPUT_QUIET ERROR_VARIABLE _err)
ps_check("unknown map: exit ${_rc}: ${_err}" _rc EQUAL 5 AND _err MATCHES "artmap\\.unknown_profile")
ps_check("unknown map: a folder was left behind" NOT EXISTS "${WORK}/none")

# A drive that does not exist: the first letter without one.
if(CMAKE_HOST_WIN32)
    set(_free "")
    foreach(_letter Z Y X W V U T S R Q P O N M L K J I H G F E D)
        if(NOT _free AND NOT EXISTS "${_letter}:/")
            set(_free ${_letter})
        endif()
    endforeach()
    if(_free)
        export_to("${_free}:/songs/new" song.mgproj)
        ps_check("missing drive ${_free}: exit ${_rc}: ${_err}" _rc EQUAL 3 AND _err MATCHES "production\\.no_parent")
    else()
        message("midi_export_creates_folders: every drive letter is in use, the missing drive was not checked")
    endif()
endif()

# A file stands where a folder is needed, directly and one level up.
file(WRITE "${WORK}/plain" "keep me")
foreach(_dir plain plain/deep)
    export_to("${WORK}/${_dir}" song.mgproj)
    ps_check("${_dir}: exit ${_rc}: ${_err}" _rc EQUAL 3 AND _err MATCHES "production\\.no_parent")
endforeach()
file(READ "${WORK}/plain" _text)
ps_check("the file in the path changed" _text STREQUAL "keep me")

file(SHA256 "${WORK}/song.mgproj" _after)
ps_check("the song file changed" _before STREQUAL _after)
message("midi_export_creates_folders: OK")
