cmake_minimum_required(VERSION 3.24)
project(SonicBattlePC VERSION 1.1.0 LANGUAGES C CXX)

set(GAME_TOML "game.toml" CACHE STRING "Configuracion del cartucho")
option(PRUEBA_TECNICA "Usar la mini ROM de prueba" OFF)
# Perfil de distribucion del motor: optimizado, sin registros de depuracion y sin compilar nada al jugar.
set(GBARECOMP_BUILD_PROFILE release CACHE STRING "quick, review o release")
# El codigo traducido es enorme: con mas optimizacion tarda mucho en compilar y apenas se nota.
set(OPT_TRADUCIDO "-O1" CACHE STRING "Optimizacion del codigo traducido")
include("${CMAKE_SOURCE_DIR}/gbarecomp/cmake/GbaGame.cmake")

file(STRINGS "${GAME_TOML}" _sha REGEX "^sha1 = " LIMIT_COUNT 1)
string(REGEX REPLACE ".*\"([0-9a-f]+)\".*" "\\1" _sha "${_sha}")
set(_defs GAME_ROM_SHA1="${_sha}")
if(PRUEBA_TECNICA)
    list(APPEND _defs PRUEBA_TECNICA=1)
endif()

gbarecomp_add_game(SonicBattlePC
    CONFIG "${GAME_TOML}" RUNTIME_CONFIG "game.toml"
    SOURCES src/game_entry.cpp src/panoramico.cpp src/escenario.cpp src/opciones.cpp src/dialogos.cpp src/rotulos.cpp src/supersonic.cpp src/minijuego.cpp src/dos_jugadores.cpp src/red.cpp DEFINITIONS ${_defs}
    MAX_FUNCTIONS 65536 WINDOW_TITLE "Sonic Battle Recompiled")
# Las mismas cuentas en cualquier procesador (partidas entre dos aparatos).
file(GLOB _port "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")
set_source_files_properties(${_port} PROPERTIES COMPILE_OPTIONS "-ffp-contract=off")
file(GLOB _traducido "${CMAKE_CURRENT_BINARY_DIR}/generated/SonicBattlePC/*.cpp")
set_source_files_properties(${_traducido} PROPERTIES COMPILE_OPTIONS "${OPT_TRADUCIDO}")

# Salida HDR de Windows (Direct3D 11 y DirectComposition).
if(WIN32)
    target_sources(gbarecomp_runtime PRIVATE "${CMAKE_SOURCE_DIR}/gbarecomp/src/runtime/hdr_output.cpp")
    target_link_libraries(gbarecomp_runtime PUBLIC d3d11 dxgi dcomp ws2_32 iphlpapi)
endif()

# Mine Hunt es un programa aparte dentro de la ROM: se extrae y se traduce como el principal.
if(NOT PRUEBA_TECNICA)
    find_package(Python3 3.11 REQUIRED COMPONENTS Interpreter)
    set(_mine "${CMAKE_CURRENT_BINARY_DIR}/generated/minijuego")
    file(MAKE_DIRECTORY "${_mine}")
    execute_process(COMMAND "${Python3_EXECUTABLE}" -I "${CMAKE_SOURCE_DIR}/src/minijuego.py" "${GBARECOMP_ROM}" "${_mine}/mine.bin"
        COMMAND_ERROR_IS_FATAL ANY)
    execute_process(COMMAND "${GBARECOMP_RECOMPILER}" --rom "${_mine}/mine.bin" --config "${CMAKE_SOURCE_DIR}/minijuego.toml"
        --codegen-shards 8 --output-prefix mine_ --out "${_mine}" OUTPUT_FILE "${_mine}/generacion.log" ERROR_FILE "${_mine}/generacion.err"
        COMMAND_ERROR_IS_FATAL ANY)
    file(GLOB _mine_src "${_mine}/mine_*.cpp")
    target_sources(SonicBattlePC PRIVATE ${_mine_src})
    set_source_files_properties(${_mine_src} PROPERTIES INCLUDE_DIRECTORIES "${_mine}"
        COMPILE_OPTIONS "${OPT_TRADUCIDO};-Wno-unused-label;-Wno-unused-variable;-Wno-unused-but-set-variable")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/minijuego.toml" "${CMAKE_SOURCE_DIR}/src/minijuego.py")
endif()
