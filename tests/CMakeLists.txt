add_executable(route-tests sim/route.cpp)
target_link_libraries(route-tests PRIVATE simulation)
if(EMSCRIPTEN)
    target_link_options(route-tests PRIVATE -sENVIRONMENT=node)
endif()
add_test(NAME replay COMMAND route-tests)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS sim/route.hash)
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/sim/route.hash" golden)
target_compile_definitions(route-tests PRIVATE EXPECTED_ROUTE=0x${golden}u)

add_executable(track-tests unit/track.cpp ../src/world/track.cpp)
target_link_libraries(track-tests PRIVATE simulation engine::render)
if(EMSCRIPTEN)
    target_link_options(track-tests PRIVATE -sENVIRONMENT=node -sALLOW_MEMORY_GROWTH=1)
endif()
add_test(NAME rigid-track COMMAND track-tests)

foreach(check IN ITEMS tools/check.mjs tools/provenance/check.mjs tools/engine/check-patches.mjs
                       .github/scripts/gen-pr-template.mjs)
    add_test(NAME "${check}" COMMAND "${NODE}" "${check}" --check WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
endforeach()
add_test(NAME guard-tests COMMAND "${NODE}" --test "tests/unit/*.test.mjs"
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
