# The executables a disc must have are named in more than one file, and a disc
# that one accepts and another refuses reaches a player as a refusal the app's
# own check never gave (the installer inside the runtime is told the hashes by
# CMakeLists.txt; the Android app's check of a disc is android/app/
# build.gradle.kts's kit table). This reads those two and fails when they differ:
#
#   cmake -P tests/xex_hashes_test.cmake
#
# It needs no disc, no game file and no build: only the two files' text.
cmake_minimum_required(VERSION 3.20)

get_filename_component(root "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)

function(read_text variable relative)
    file(READ "${root}/${relative}" text)
    set(${variable} "${text}" PARENT_SCOPE)
endfunction()

read_text(cmake "CMakeLists.txt")
read_text(gradle "android/app/build.gradle.kts")

# Told from inside the helpers, so kept where every scope sees it.
function(problem text)
    set_property(GLOBAL APPEND PROPERTY problems "\n  ${text}")
endfunction()

# The hash a pattern's first group captured in [text], which must be one
# sha256; empty (with a problem told) when it is not there.
function(capture variable text pattern what)
    string(REGEX MATCH "${pattern}" found "${text}")
    set(hash "${CMAKE_MATCH_1}")
    string(LENGTH "${hash}" length)
    if(NOT found OR NOT length EQUAL 64)
        problem("${what}: no sha256 found by ${pattern}")
        set(hash "")
    endif()
    set(${variable} "${hash}" PARENT_SCOPE)
endfunction()

# Every hash [pattern] captures in [text], in the order they come.
function(capture_all variable text pattern what expected)
    string(REGEX MATCHALL "${pattern}" found "${text}")
    set(hashes "")
    foreach(one IN LISTS found)
        string(REGEX MATCH "${pattern}" ignored "${one}")
        string(LENGTH "${CMAKE_MATCH_1}" length)
        if(NOT length EQUAL 64)
            problem("${what}: '${CMAKE_MATCH_1}' is not a sha256")
        endif()
        list(APPEND hashes "${CMAKE_MATCH_1}")
    endforeach()
    list(LENGTH hashes count)
    if(NOT count EQUAL expected)
        problem("${what}: ${count} hashes found by ${pattern}, ${expected} expected")
    endif()
    set(${variable} "${hashes}" PARENT_SCOPE)
endfunction()

function(same what a b)
    if(NOT "${a}" STREQUAL "${b}")
        problem("${what}: ${a} is not ${b}")
    endif()
endfunction()

# CMakeLists.txt's Black Ops III defaults, in the order its lines come: the
# multiplayer (default.xex) first, then the zombies (default_zm.xex).
capture_all(cmake_bo3 "${cmake}" "set\\(mw3_xex_hash_[SM]P \"([0-9a-f]+)\"\\)" "CMakeLists.txt Black Ops III defaults" 2)
list(GET cmake_bo3 0 cmake_bo3_sp)
list(GET cmake_bo3 1 cmake_bo3_mp)

# The app's check of a disc, per title of the kit: the multiplayer (bo3) and
# the zombies (bo3zm), each the SHA-256 of the disc's executable the runtime
# makes its title update 5 from.
capture_all(kit_bo3 "${gradle}" "discSha256 = listOf\\(\"([0-9a-f]+)\"\\)" "the kit's Black Ops III" 2)
list(GET kit_bo3 0 kit_bo3_sp)
list(GET kit_bo3 1 kit_bo3_mp)
same("the kit's bo3 and CMakeLists.txt's" "${kit_bo3_sp}" "${cmake_bo3_sp}")
same("the kit's bo3zm and CMakeLists.txt's" "${kit_bo3_mp}" "${cmake_bo3_mp}")

get_property(problems GLOBAL PROPERTY problems)
if(problems)
    string(REPLACE ";" "" problems "${problems}")
    message(FATAL_ERROR "The files that name the executables a disc must have disagree:${problems}")
endif()
message(STATUS "The executables' hashes agree in CMakeLists.txt and the app's kit")
