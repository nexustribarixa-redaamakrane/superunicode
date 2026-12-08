cmake_minimum_required(VERSION 3.10)
project(superunicode C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# Public Include Directory
include_directories(include)

# Static Library Target (Freestanding Core)
add_library(superunicode_static STATIC
    src/sutf_encode.c
    src/sutf_decode.c
    src/sucs_string.c
    src/sucs_trap.c
    src/sucs_ucd_names.c
    src/sucs_mutability.c
    src/sucs_mutability_rules.inc
    src/sucs_conv.c
)

set_source_files_properties(src/sucs_mutability_rules.inc PROPERTIES
    HEADER_FILE_ONLY TRUE
)

set_target_properties(superunicode_static PROPERTIES
    OUTPUT_NAME superunicode_static
    ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/bin
)

# Apply freestanding flags to core library
if(MSVC)
    target_compile_options(superunicode_static PRIVATE /W3)
else()
    target_compile_options(superunicode_static PRIVATE -std=c99 -nostdlib -ffreestanding)
endif()

# Subdirectories
enable_testing()
add_subdirectory(tests)
add_subdirectory(tools)

# Offline generator consistency check (no U18 download required). Verifies the
# committed manifest, generated C rule include, rename aliases, name DB state,
# and the annotated NamesList against each other.
find_program(SUPERUNICODE_PYTHON3 NAMES python3 python)
if(SUPERUNICODE_PYTHON3)
    add_test(NAME test_suvmp_manifest
        COMMAND ${SUPERUNICODE_PYTHON3} ${CMAKE_CURRENT_SOURCE_DIR}/tools/gen_suvmp.py --check-local
    )
endif()

