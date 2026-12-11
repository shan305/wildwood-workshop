cmake_minimum_required(VERSION 3.20)
project(WildwoodWorkshop LANGUAGES CXX)

add_library(wildwood
    engine/src/content.cpp
    engine/src/game.cpp
    engine/src/save.cpp
    engine/src/wire.cpp
)
target_include_directories(wildwood PUBLIC engine/include)
target_compile_features(wildwood PUBLIC cxx_std_20)
set_target_properties(wildwood PROPERTIES CXX_EXTENSIONS OFF)
if(MSVC)
    target_compile_options(wildwood PRIVATE /W4)
else()
    target_compile_options(wildwood PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(EMSCRIPTEN)
    add_executable(workshop engine/src/browser.cpp)
    target_link_libraries(workshop PRIVATE wildwood)
    set_target_properties(workshop PROPERTIES SUFFIX ".mjs")
    target_link_options(workshop PRIVATE
        --no-entry
        -fexceptions
        "-sDISABLE_EXCEPTION_CATCHING=0"
        "-sMODULARIZE=1"
        "-sEXPORT_ES6=1"
        "-sENVIRONMENT=web,node"
        "-sALLOW_MEMORY_GROWTH=1"
        "-sEXPORTED_RUNTIME_METHODS=['ccall']"
    )
    target_compile_options(wildwood PRIVATE -fexceptions)
    target_compile_options(workshop PRIVATE -fexceptions)
else()
    target_sources(wildwood PRIVATE engine/src/audit.cpp)
    add_executable(content-check engine/tools/content-check.cpp)
    target_link_libraries(content-check PRIVATE wildwood)
    include(CTest)
    if(BUILD_TESTING)
        foreach(suite content game save wire journey audit)
            add_executable(test_${suite} engine/tests/${suite}.cpp)
            target_link_libraries(test_${suite} PRIVATE wildwood)
            add_test(NAME ${suite} COMMAND test_${suite} "${PROJECT_SOURCE_DIR}/content")
        endforeach()
    endif()
endif()
