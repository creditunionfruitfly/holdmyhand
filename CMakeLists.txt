cmake_minimum_required(VERSION 3.28)
project(HoldMyHand LANGUAGES CXX)
include(CTest)
option(HMH_PLAYER "Build the Direct3D 12 or WebGPU player" OFF)
option(HMH_GPU_TIMING "Enable the local timestamp probe" OFF)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)
if(MSVC)
    # Leave /fp:precise at its default.
    add_compile_options(/utf-8 /Zc:__cplusplus /permissive-)
else()
    add_compile_options(-ffp-contract=off)
endif()
find_program(NODE node REQUIRED NO_CMAKE_FIND_ROOT_PATH)
if(EMSCRIPTEN)
    set(CMAKE_CROSSCOMPILING_EMULATOR "${NODE}")
    file(WRITE "${CMAKE_BINARY_DIR}/package.json" [=[{"type":"commonjs"}]=])
elseif(HMH_PLAYER AND NOT (WIN32 AND MSVC AND CMAKE_SIZEOF_VOID_P EQUAL 8))
    message(FATAL_ERROR "Use a VS 2022 x64 developer shell, Emscripten, or the cpu preset.")
endif()

set(ENGINE_BUILD_DEVICE ${HMH_PLAYER})
set(ENGINE_BUILD_ASSETS ON)
set(ENGINE_BUILD_ANIMATION ON)
add_subdirectory(extern/raysynapse/engine renderer)

set(generated "${CMAKE_BINARY_DIR}/generated")
file(GLOB seeds CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/data/*.json")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${seeds} tools/configure.mjs tools/engine/display.mjs
    tools/character/grasp.mjs art/character/rig/skeleton.json
    tools/audio/configure.mjs audio/score/manifest.json audio/sfx/manifest.json
    audio/score/temple.json audio/sfx/temple.json
    audio/score/sahara.json audio/sfx/sahara.json
    audio/score/tokyo.json audio/sfx/tokyo.json audio/score/miami.json audio/sfx/miami.json)
execute_process(COMMAND "${NODE}" tools/configure.mjs "${generated}" "${HMH_GPU_TIMING}"
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}" COMMAND_ERROR_IS_FATAL ANY)
add_library(simulation STATIC src/core/simulation.cpp src/rig/tether.cpp src/run/race.cpp src/run/pose.cpp)
target_include_directories(simulation PUBLIC src "${generated}")
add_library(controls STATIC src/input/controls.cpp src/save/preferences.cpp src/ui/menu.cpp src/ui/panel.cpp)
target_link_libraries(controls PUBLIC simulation engine::animation)
add_library(performance STATIC src/rig/performance.cpp src/rig/hold.cpp src/character/clasp.cpp)
target_include_directories(performance PUBLIC src "${generated}")
target_link_libraries(performance PUBLIC engine::animation)
add_library(transport STATIC src/render/gi/bvh.cpp src/render/gi/trace.cpp src/render/gi/project.cpp
    src/render/gi/day.cpp src/render/gi/grids.cpp)
target_include_directories(transport PUBLIC src "${generated}")
target_link_libraries(transport PUBLIC engine::render PRIVATE simulation)
add_library(promenade STATIC src/world/paris.cpp src/world/streaming.cpp src/world/river.cpp src/world/shelf.cpp src/world/airspace.cpp)
target_link_libraries(promenade PUBLIC performance simulation)
add_library(sound STATIC src/audio/take.cpp src/audio/spatial.cpp src/audio/clock.cpp src/audio/print.cpp
    src/audio/live.cpp src/audio/haptics.cpp)
target_link_libraries(sound PUBLIC promenade simulation)
add_library(groom STATIC src/hair/guides.cpp src/hair/record.cpp)
target_link_libraries(groom PUBLIC performance)
if(NOT EMSCRIPTEN)
    add_executable(paris-session tools/audio/session.cpp)
    target_link_libraries(paris-session PRIVATE sound)
    add_executable(bake-groom tools/bake/groom.cpp)
    target_link_libraries(bake-groom PRIVATE groom)
    add_executable(bake-quay tools/bake/quay.cpp)
    target_link_libraries(bake-quay PRIVATE transport promenade)
    add_executable(bake-temple tools/bake/flood.cpp)
    target_link_libraries(bake-temple PRIVATE transport promenade)
    add_executable(bake-sahara tools/bake/erg.cpp)
    target_link_libraries(bake-sahara PRIVATE transport promenade)
    add_executable(bake-squall tools/bake/squall.cpp)
    target_link_libraries(bake-squall PRIVATE transport simulation)
    add_executable(bake-smoke tools/bake/squall.cpp)
    target_compile_definitions(bake-smoke PRIVATE HMH_SMOKE=1)
    target_link_libraries(bake-smoke PRIVATE transport simulation)
    add_executable(bake-neva tools/bake/neva.cpp)
    target_link_libraries(bake-neva PRIVATE transport promenade)
    add_executable(bake-pearl tools/bake/squall.cpp)
    target_compile_definitions(bake-pearl PRIVATE HMH_PEARL=1)
    target_link_libraries(bake-pearl PRIVATE transport simulation)
    add_executable(bake-polar tools/bake/polar.cpp)
    target_link_libraries(bake-polar PRIVATE transport promenade)
    add_executable(bake-orrery tools/bake/orrery.cpp)
    target_link_libraries(bake-orrery PRIVATE transport promenade)
    add_executable(bake-cloudbank tools/bake/cloudbank.cpp)
    target_link_libraries(bake-cloudbank PRIVATE simulation)
    add_executable(bake-cirrus tools/bake/squall.cpp)
    target_compile_definitions(bake-cirrus PRIVATE HMH_CIRRUS=1)
    target_link_libraries(bake-cirrus PRIVATE transport simulation)
    add_executable(bake-australia tools/bake/ember.cpp)
    target_link_libraries(bake-australia PRIVATE transport promenade)
    add_executable(bake-miami tools/bake/tide.cpp)
    target_link_libraries(bake-miami PRIVATE transport promenade)
    add_executable(bake-tokyo tools/bake/neon.cpp)
    target_link_libraries(bake-tokyo PRIVATE transport promenade)
    add_executable(tokyo-timeline tools/stages/tokyo/timeline.cpp)
    target_link_libraries(tokyo-timeline PRIVATE promenade)
    add_executable(bake-umbrellas tools/bake/umbrellas.cpp)
    target_link_libraries(bake-umbrellas PRIVATE transport promenade)
    add_executable(bake-contact tools/bake/occlusion.cpp)
    target_link_libraries(bake-contact PRIVATE transport performance)
endif()
add_library(review STATIC src/render/review.cpp src/render/live.cpp src/render/follower.cpp src/render/visibility.cpp src/render/contact.cpp src/render/iris.cpp src/render/weave.cpp src/render/contours.cpp src/world/track.cpp src/hair/cards.cpp)
target_link_libraries(review PUBLIC groom simulation promenade transport sound)
if(EMSCRIPTEN)
    # Use the same strict SIMD target engine-animation already links.
    set_source_files_properties(src/hair/cards.cpp src/render/contact.cpp PROPERTIES COMPILE_OPTIONS -msimd128)
endif()

if(HMH_PLAYER)
    if(HMH_GPU_TIMING)
        target_compile_definitions(review PUBLIC HMH_GPU_TIMING=1)
        if(NOT EMSCRIPTEN)
            target_compile_definitions(engine-device PUBLIC ENGINE_STUDIO_BENCHMARK=1)
        endif()
    endif()
    add_executable(holdmyhand src/render/pipeline.cpp)
    target_link_libraries(holdmyhand PRIVATE review sound controls engine::device)
    engine_stage_pipeline(holdmyhand)
    engine_stage_photometric(holdmyhand)
    engine_stage_hud(holdmyhand)
    # Game-owned Slang pair for the raster differential-motion profile.
    # The capsule continues to select the stock scene shaders above.
    set(profile "${CMAKE_CURRENT_BINARY_DIR}/portrait")
    set(transport "${CMAKE_CURRENT_SOURCE_DIR}/extern/raysynapse/engine/device/shaders/transport.slang")
    engine_shader(camera "${profile}" physical-motion-scene-vs "${transport}" vsScene vertex
        -DDIFFERENTIAL_MOTION=1 -DPRECISE_CAMERA=1)
    engine_shader(surface "${profile}" physical-motion-scene-ps "${CMAKE_CURRENT_SOURCE_DIR}/shaders/beauty.slang"
        psScene fragment -DPHOTOMETRIC=1 -DDIFFERENTIAL_MOTION=1 -I "${generated}")
    add_custom_command(OUTPUT "${surface}" APPEND DEPENDS "${generated}/portrait.slang"
        "${generated}/field.slang" "${CMAKE_CURRENT_SOURCE_DIR}/shaders/daylight.slang"
        "${generated}/flood.slang" "${CMAKE_CURRENT_SOURCE_DIR}/shaders/chambers.slang"
        "${generated}/erg.slang" "${CMAKE_CURRENT_SOURCE_DIR}/shaders/sahara.slang"
        "${generated}/neon.slang" "${CMAKE_CURRENT_SOURCE_DIR}/shaders/tokyo.slang"
        "${generated}/squall.slang" "${generated}/tide.slang" "${CMAKE_CURRENT_SOURCE_DIR}/shaders/miami.slang"
        "${generated}/ember.slang" "${CMAKE_CURRENT_SOURCE_DIR}/shaders/creek.slang"
        "${generated}/night.slang" "${CMAKE_CURRENT_SOURCE_DIR}/shaders/white.slang"
        "${CMAKE_CURRENT_SOURCE_DIR}/shaders/channel.slang" "${generated}/frost.slang"
        "${CMAKE_CURRENT_SOURCE_DIR}/shaders/shelf.slang" "${CMAKE_CURRENT_SOURCE_DIR}/shaders/inlet.slang"
        "${generated}/daybreak.slang" "${CMAKE_CURRENT_SOURCE_DIR}/shaders/descent.slang")
    # Keep the stock resolve for the capsule via the non-motion branch.
    # Compile each texture type separately, including the temporal presets.
    engine_shader(temporal "${profile}" physical-resolve-ps
        "${CMAKE_CURRENT_SOURCE_DIR}/shaders/coverage.slang" psResolve fragment
        -DPHOTOMETRIC=1 -I "${generated}")
    add_custom_command(OUTPUT "${temporal}" APPEND DEPENDS "${generated}/portrait.slang")
    engine_shader(coverage "${profile}" physical-resolve4-ps
        "${CMAKE_CURRENT_SOURCE_DIR}/shaders/coverage.slang" psResolve fragment
        -DPHOTOMETRIC=1 -DFOUR_SAMPLES=1 -I "${generated}")
    add_custom_command(OUTPUT "${coverage}" APPEND DEPENDS "${generated}/portrait.slang")
    if(EMSCRIPTEN)
        get_property(files TARGET holdmyhand PROPERTY LINK_OPTIONS)
        list(FILTER files EXCLUDE REGEX "physical-resolve4?-ps[.]wgsl@/shaders/")
        set_property(TARGET holdmyhand PROPERTY LINK_OPTIONS "${files}")
    endif()
    add_custom_target(performer-shaders DEPENDS "${surface}" "${camera}" "${coverage}" "${temporal}")
    set_property(TARGET performer-shaders PROPERTY FILES "${surface};${camera};${coverage};${temporal}")
    engine_stage_shaders(holdmyhand performer-shaders)
    if(EMSCRIPTEN)
        set(player "${CMAKE_BINARY_DIR}/site")
        target_sources(holdmyhand PRIVATE src/platform/web/main.cpp)
        # A classic script reads the device from the page's global Module before startup.
        set_target_properties(holdmyhand PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${player}" SUFFIX ".js")
        target_link_options(holdmyhand PRIVATE -sALLOW_MEMORY_GROWTH=1 -sENVIRONMENT=web
            -sNO_EXIT_RUNTIME=1 --no-entry -sEXPORTED_RUNTIME_METHODS=UTF8ToString,FS,HEAPU8)
        # Isolated CPU-only worker, independent linear memory, one pose per message.
        add_executable(groom-worker src/platform/web/groom.cpp)
        target_link_libraries(groom-worker PRIVATE review)
        set_target_properties(groom-worker PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${player}"
            OUTPUT_NAME "groom" SUFFIX ".mjs")
        target_link_options(groom-worker PRIVATE -sALLOW_MEMORY_GROWTH=1 -sENVIRONMENT=worker -sMODULARIZE=1
            -sEXPORT_ES6=1 --no-entry -sEXPORTED_RUNTIME_METHODS=FS,HEAPU8)
        add_dependencies(holdmyhand groom-worker)
        foreach(asset archive.mjs prepare.mjs groom-worker.mjs index.html boot.mjs review.mjs play.mjs feedback.mjs quality.mjs preferences.mjs bindings.mjs play.css sound.mjs transport.mjs transport.css)
            configure_file(src/platform/web/${asset} "${player}/${asset}" COPYONLY)
        endforeach()
        if(HMH_GPU_TIMING)
            configure_file(src/platform/web/timing.mjs "${player}/timing.mjs" COPYONLY)
        endif()
        configure_file("${generated}/arrangement.mjs" "${player}/arrangement.mjs" COPYONLY)
        configure_file("${generated}/settings.mjs" "${player}/settings.mjs" COPYONLY)
        set(sdk "$ENV{EMSDK}/upstream/emscripten")
        set(licenses "${player}/licenses")
        configure_file("${sdk}/LICENSE" "${licenses}/emscripten.txt" COPYONLY)
        configure_file("${sdk}/system/lib/libc/musl/COPYRIGHT" "${licenses}/musl.txt" COPYONLY)
        foreach(lib compiler-rt libcxx libcxxabi libunwind llvm-libc)
            configure_file("${sdk}/system/lib/${lib}/LICENSE.TXT" "${licenses}/${lib}.txt" COPYONLY)
        endforeach()
        # The first compilation fetches the port. Its files need not exist at configure time.
        set(port "${sdk}/cache/ports/emdawnwebgpu/emdawnwebgpu_pkg")
        add_custom_command(TARGET holdmyhand POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${port}/webgpu/src/LICENSE" "${licenses}/dawn.txt"
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${port}/webgpu_cpp/LICENSE" "${licenses}/webgpu-cpp.txt"
            VERBATIM)
    else()
        set(player "${CMAKE_BINARY_DIR}")
        target_sources(holdmyhand PRIVATE src/platform/win32/main.cpp src/platform/win32/run.cpp)
        target_compile_definitions(holdmyhand PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)
        # Only ship shader outputs attached to this player by the stage calls.
        get_target_property(inputs holdmyhand LINK_DEPENDS)
        set(shader_names "")
        foreach(input IN LISTS inputs)
            if(input MATCHES "[.]dxil$")
                get_filename_component(name "${input}" NAME)
                list(APPEND shader_names "${name}")
            endif()
        endforeach()
        list(REMOVE_DUPLICATES shader_names)
        list(JOIN shader_names "\n" manifest)
        file(WRITE "${player}/shader-files.txt" "${manifest}\n")
        target_link_libraries(holdmyhand PRIVATE user32 ole32 xaudio2 xinput)
    endif()
    # Use the same declared paths for both hosts and release archives.
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS tools/assets.mjs)
    execute_process(COMMAND "${NODE}" tools/assets.mjs --paths
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}" OUTPUT_VARIABLE runtime_assets COMMAND_ERROR_IS_FATAL ANY)
    foreach(asset IN LISTS runtime_assets)
        configure_file("assets/${asset}" "${player}/assets/${asset}" COPYONLY)
    endforeach()
    include(FetchContent)
    FetchContent_GetProperties(glm)
    configure_file("${glm_SOURCE_DIR}/copying.txt" "${player}/licenses/glm.txt" COPYONLY)
    configure_file(NOTICES.md "${player}/NOTICES.md" COPYONLY)
    configure_file(CREDITS.md "${player}/CREDITS.md" COPYONLY)
endif()

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
