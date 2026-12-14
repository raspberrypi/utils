cmake_minimum_required(VERSION 3.10...3.27)

# Builds the example artefacts as manifest artefacts, printing their mhashes.
# This is a standalone project, not part of the top-level build, and nothing
# is installed.

project(otamaker-artefacts NONE)

# Use the otamaker from the same checkout, so that the mhashes match README.md
set(OTAMAKER ${CMAKE_CURRENT_SOURCE_DIR}/../otamaker)

set(ARTEFACTS)

# add_artefact(<name> <payload>...)
# Builds <name>.tar.zst from <name>.yaml, which uses the listed payload files
function(add_artefact name)
    set(out ${CMAKE_CURRENT_BINARY_DIR}/${name}.tar.zst)
    set(deps ${CMAKE_CURRENT_SOURCE_DIR}/${name}.yaml ${OTAMAKER})
    foreach(payload ${ARGN})
        list(APPEND deps ${CMAKE_CURRENT_SOURCE_DIR}/${payload})
    endforeach()
    add_custom_command(
        OUTPUT ${out} ${out}.manifest.sha256sum
        COMMAND ${OTAMAKER} -m -w -C ${CMAKE_CURRENT_SOURCE_DIR}
                ${CMAKE_CURRENT_SOURCE_DIR}/${name}.yaml ${out}
        DEPENDS ${deps}
        COMMENT "Building artefact ${name}"
        VERBATIM)
    set(ARTEFACTS ${ARTEFACTS} ${out} PARENT_SCOPE)
endfunction()

add_artefact(aptupgrade aptupgradescript)
add_artefact(blinky blinky)
add_artefact(sysinfo sysinfo)

add_custom_target(artefacts ALL DEPENDS ${ARTEFACTS})
