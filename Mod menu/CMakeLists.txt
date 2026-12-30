cmake_minimum_required(VERSION 3.20)
project(nfsmod_dxgi_proxy LANGUAGES C CXX ASM_MASM)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(GEN_DIR     "${CMAKE_CURRENT_SOURCE_DIR}/build/gen")
set(IMGUI_DIR   "${CMAKE_CURRENT_SOURCE_DIR}/deps/imgui")
set(MINHOOK_DIR "${CMAKE_CURRENT_SOURCE_DIR}/deps/minhook")

# Arquivos gerados devem existir ANTES do configure (build.bat roda
# tools\gen_proxy.ps1 primeiro).
if(NOT EXISTS "${GEN_DIR}/proxy.def" OR NOT EXISTS "${GEN_DIR}/proxy_stubs.asm" OR NOT EXISTS "${GEN_DIR}/proxy_names.h")
    message(FATAL_ERROR "Arquivos gerados ausentes em ${GEN_DIR}. Rode Mod menu\\build.bat (ele gera proxy.def/proxy_stubs.asm/proxy_names.h antes do CMake).")
endif()

set(IMGUI_SOURCES
    "${IMGUI_DIR}/imgui.cpp"
    "${IMGUI_DIR}/imgui_draw.cpp"
    "${IMGUI_DIR}/imgui_tables.cpp"
    "${IMGUI_DIR}/imgui_widgets.cpp"
    "${IMGUI_DIR}/backends/imgui_impl_dx11.cpp"
    "${IMGUI_DIR}/backends/imgui_impl_win32.cpp"
)

set(MINHOOK_SOURCES
    "${MINHOOK_DIR}/src/buffer.c"
    "${MINHOOK_DIR}/src/hook.c"
    "${MINHOOK_DIR}/src/trampoline.c"
    "${MINHOOK_DIR}/src/HDE/hde32.c"
    "${MINHOOK_DIR}/src/HDE/hde64.c"
)

set(COMMON_SOURCES
    core/log.cpp
    proxy.cpp
    overlay.cpp
    ${IMGUI_SOURCES}
    ${MINHOOK_SOURCES}
    "${GEN_DIR}/proxy_stubs.asm"
)

set(COMMON_INCLUDES
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${GEN_DIR}"
    "${IMGUI_DIR}"
    "${IMGUI_DIR}/backends"
    "${MINHOOK_DIR}/include"
)

set(CXX_FLAGS
    $<$<COMPILE_LANGUAGE:CXX>:/W3>
    $<$<COMPILE_LANGUAGE:CXX>:/sdl>
    $<$<COMPILE_LANGUAGE:CXX>:/permissive->
    $<$<COMPILE_LANGUAGE:CXX>:/utf-8>
)

# --------------------------------------------------------------------------
# Alvo Fase 5: proxy vazia (somente log) - mantida intacta em build\Release
# --------------------------------------------------------------------------
add_library(dxgi SHARED
    core/log.cpp
    proxy.cpp
    "${GEN_DIR}/proxy_stubs.asm"
)
target_include_directories(dxgi PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${GEN_DIR}"
)
target_sources(dxgi PRIVATE "${GEN_DIR}/proxy.def")
target_compile_definitions(dxgi PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(dxgi PRIVATE ${CXX_FLAGS})
set_target_properties(dxgi PROPERTIES
    OUTPUT_NAME "dxgi"
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_CURRENT_SOURCE_DIR}/build/Release"
)

# --------------------------------------------------------------------------
# Alvo Fase 6 / B1: overlay vazio (janela de teste, tecla Insert)
# Saida: build\B1\dxgi.dll
# --------------------------------------------------------------------------
add_library(dxgi_b1 SHARED ${COMMON_SOURCES})
target_include_directories(dxgi_b1 PRIVATE ${COMMON_INCLUDES})
target_sources(dxgi_b1 PRIVATE "${GEN_DIR}/proxy.def")
target_compile_definitions(dxgi_b1 PRIVATE NFSMOD_VERSAO_STR=\"b1\" NFSMOD_ALVO_STR=\"B1\" UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(dxgi_b1 PRIVATE ${CXX_FLAGS})
target_link_libraries(dxgi_b1 PRIVATE d3d11 dxguid)
set_target_properties(dxgi_b1 PROPERTIES
    OUTPUT_NAME "dxgi"
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_CURRENT_SOURCE_DIR}/build/B1"
)

# --------------------------------------------------------------------------
# Alvo Fase 6 / B2: overlay + painel de dinheiro (somente leitura)
# Saida: build\B2\dxgi.dll
# --------------------------------------------------------------------------
add_library(dxgi_b2 SHARED
    ${COMMON_SOURCES}
    modules/money_reader.cpp
    ui/panels_dinheiro.cpp
)
target_include_directories(dxgi_b2 PRIVATE ${COMMON_INCLUDES})
target_sources(dxgi_b2 PRIVATE "${GEN_DIR}/proxy.def")
target_compile_definitions(dxgi_b2 PRIVATE
    NFSMOD_B2
    NFSMOD_VERSAO_STR=\"b2v2\" NFSMOD_ALVO_STR=\"B2\"
    UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX
)
target_compile_options(dxgi_b2 PRIVATE ${CXX_FLAGS})
target_link_libraries(dxgi_b2 PRIVATE d3d11 dxguid)
set_target_properties(dxgi_b2 PROPERTIES
    OUTPUT_NAME "dxgi"
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_CURRENT_SOURCE_DIR}/build/B2"
)

add_library(dxgi_b2slider SHARED
    ${COMMON_SOURCES}
    modules/money_reader.cpp
    modules/money_writer.cpp
    ui/panels_dinheiro.cpp
)
target_include_directories(dxgi_b2slider PRIVATE ${COMMON_INCLUDES})
target_sources(dxgi_b2slider PRIVATE "${GEN_DIR}/proxy.def")
target_compile_definitions(dxgi_b2slider PRIVATE
    NFSMOD_B2
    NFSMOD_B2_SLIDER
    NFSMOD_VERSAO_STR=\"b2v3\" NFSMOD_ALVO_STR=\"B2SLIDER\"
    UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX
)
target_compile_options(dxgi_b2slider PRIVATE ${CXX_FLAGS})
target_link_libraries(dxgi_b2slider PRIVATE d3d11 dxguid)
set_target_properties(dxgi_b2slider PROPERTIES
    OUTPUT_NAME "dxgi"
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_CURRENT_SOURCE_DIR}/build/B2S"
)

# --------------------------------------------------------------------------
# Alvo B2v4: cadeias de dinheiro corrigidas (0x718 saldo, 0x720 copia,
# 0x6D8 corrida), 3 slots no painel e validacao de faixa na escrita.
# Saida: build\B2V4\dxgi.dll
# --------------------------------------------------------------------------
add_library(dxgi_b2v4 SHARED
    ${COMMON_SOURCES}
    modules/money_reader.cpp
    modules/money_writer.cpp
    ui/panels_dinheiro.cpp
)
target_include_directories(dxgi_b2v4 PRIVATE ${COMMON_INCLUDES})
target_sources(dxgi_b2v4 PRIVATE "${GEN_DIR}/proxy.def")
target_compile_definitions(dxgi_b2v4 PRIVATE
    NFSMOD_B2
    NFSMOD_B2_SLIDER
    NFSMOD_VERSAO_STR=\"b2v4\" NFSMOD_ALVO_STR=\"B2V4\"
    UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX
)
target_compile_options(dxgi_b2v4 PRIVATE ${CXX_FLAGS})
target_link_libraries(dxgi_b2v4 PRIVATE d3d11 dxguid)
set_target_properties(dxgi_b2v4 PROPERTIES
    OUTPUT_NAME "dxgi"
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_CURRENT_SOURCE_DIR}/build/B2V4"
)

# --------------------------------------------------------------------------
# Alvo B2v5: b2v4 + visibilidade do painel (janela posicionada/redimensionada,
# cabecalho "Dinheiro" aberto na primeira vez, versao visivel na janela).
# Saida: build\B2V5\dxgi.dll
# --------------------------------------------------------------------------
add_library(dxgi_b2v5 SHARED
    ${COMMON_SOURCES}
    modules/money_reader.cpp
    modules/money_writer.cpp
    ui/panels_dinheiro.cpp
)
target_include_directories(dxgi_b2v5 PRIVATE ${COMMON_INCLUDES})
target_sources(dxgi_b2v5 PRIVATE "${GEN_DIR}/proxy.def")
target_compile_definitions(dxgi_b2v5 PRIVATE
    NFSMOD_B2
    NFSMOD_B2_SLIDER
    NFSMOD_VERSAO_STR=\"b2v5\" NFSMOD_ALVO_STR=\"B2V5\"
    UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX
)
target_compile_options(dxgi_b2v5 PRIVATE ${CXX_FLAGS})
target_link_libraries(dxgi_b2v5 PRIVATE d3d11 dxguid)
set_target_properties(dxgi_b2v5 PROPERTIES
    OUTPUT_NAME "dxgi"
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_CURRENT_SOURCE_DIR}/build/B2V5"
)

# --------------------------------------------------------------------------
# Alvo B2v6: b2v5 + clique restaurado (polling GetAsyncKeyState ->
# AddMouseButtonEvent no ImGui), fix aprovado na b1v5a que se perdeu quando
# overlay.cpp foi restaurado ao original.
# Saida: build\B2V6\dxgi.dll
# --------------------------------------------------------------------------
add_library(dxgi_b2v6 SHARED
    ${COMMON_SOURCES}
    modules/money_reader.cpp
    modules/money_writer.cpp
    ui/panels_dinheiro.cpp
)
target_include_directories(dxgi_b2v6 PRIVATE ${COMMON_INCLUDES})
target_sources(dxgi_b2v6 PRIVATE "${GEN_DIR}/proxy.def")
target_compile_definitions(dxgi_b2v6 PRIVATE
    NFSMOD_B2
    NFSMOD_B2_SLIDER
    NFSMOD_VERSAO_STR=\"b2v6\" NFSMOD_ALVO_STR=\"B2V6\"
    UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX
)
target_compile_options(dxgi_b2v6 PRIVATE ${CXX_FLAGS})
target_link_libraries(dxgi_b2v6 PRIVATE d3d11 dxguid)
set_target_properties(dxgi_b2v6 PROPERTIES
    OUTPUT_NAME "dxgi"
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_CURRENT_SOURCE_DIR}/build/B2V6"
)

# --------------------------------------------------------------------------
# Alvo DIAG: B1 + monitor de SetCursorPos/ClipCursor (somente log)
# Saida: build\DIAG\dxgi.dll
# --------------------------------------------------------------------------
add_library(dxgi_diag SHARED
    ${COMMON_SOURCES}
    diag.cpp
)
target_include_directories(dxgi_diag PRIVATE ${COMMON_INCLUDES})
target_sources(dxgi_diag PRIVATE "${GEN_DIR}/proxy.def")
target_compile_definitions(dxgi_diag PRIVATE
    NFSMOD_DIAG
    NFSMOD_VERSAO_STR=\"b1diag3\" NFSMOD_ALVO_STR=\"DIAG\"
    UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX
)
target_compile_options(dxgi_diag PRIVATE ${CXX_FLAGS})
target_link_libraries(dxgi_diag PRIVATE d3d11 dxguid)
set_target_properties(dxgi_diag PROPERTIES
    OUTPUT_NAME "dxgi"
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_CURRENT_SOURCE_DIR}/build/DIAG"
)

# Otimizacoes incrementais: overlay primeiro em B1; cada versao acrescenta
# uma mudanca. Fontes historicas mantem o comportamento sem estes defines.
foreach(variant IN ITEMS b1v6 b2v7 b2v8 b2v9)
    add_library(dxgi_${variant} SHARED ${COMMON_SOURCES})
    target_include_directories(dxgi_${variant} PRIVATE ${COMMON_INCLUDES})
    target_sources(dxgi_${variant} PRIVATE "${GEN_DIR}/proxy.def")
    target_compile_definitions(dxgi_${variant} PRIVATE
        NFSMOD_QUIET_INPUT
        NFSMOD_VERSAO_STR="${variant}" NFSMOD_ALVO_STR="${variant}"
        UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
    target_compile_options(dxgi_${variant} PRIVATE ${CXX_FLAGS})
    target_link_libraries(dxgi_${variant} PRIVATE d3d11 dxguid)
    string(TOUPPER "${variant}" variant_dir)
    set_target_properties(dxgi_${variant} PROPERTIES OUTPUT_NAME "dxgi"
        RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_CURRENT_SOURCE_DIR}/build/${variant_dir}")
    if(NOT variant STREQUAL "b1v6")
        target_sources(dxgi_${variant} PRIVATE modules/money_reader.cpp
            modules/money_writer.cpp ui/panels_dinheiro.cpp)
        target_compile_definitions(dxgi_${variant} PRIVATE NFSMOD_B2 NFSMOD_B2_SLIDER)
    endif()
endforeach()
target_compile_definitions(dxgi_b2v8 PRIVATE NFSMOD_MONEY_SNAPSHOT)
target_compile_definitions(dxgi_b2v9 PRIVATE NFSMOD_MONEY_SNAPSHOT NFSMOD_FPS_HUD)

# --------------------------------------------------------------------------
# B2v10: variante isolada com catalogo INI, telemetria sob demanda e UI nativa.
# b2v8/b2v9 e a proxy instalada nao sao modificadas por este alvo.
# Saida: build\B2V10\dxgi.dll
# --------------------------------------------------------------------------
add_library(dxgi_b2v10 SHARED
    ${COMMON_SOURCES}
    core/telemetry_catalog.cpp
    core/telemetry_resolver.cpp
    core/telemetry_memory.cpp
    core/telemetry_identity.cpp
    modules/telemetry_service.cpp
    ui/panels_telemetry.cpp
)
target_include_directories(dxgi_b2v10 PRIVATE ${COMMON_INCLUDES})
target_sources(dxgi_b2v10 PRIVATE "${GEN_DIR}/proxy.def")
target_compile_definitions(dxgi_b2v10 PRIVATE
    NFSMOD_QUIET_INPUT NFSMOD_TELEMETRY NFSMOD_FPS_HUD
    NFSMOD_VERSAO_STR="b2v10" NFSMOD_ALVO_STR="B2V10"
    UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(dxgi_b2v10 PRIVATE ${CXX_FLAGS})
target_link_libraries(dxgi_b2v10 PRIVATE d3d11 dxguid bcrypt)
set_target_properties(dxgi_b2v10 PROPERTIES OUTPUT_NAME "dxgi"
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_CURRENT_SOURCE_DIR}/build/B2V10")

# Isolated hardware variant: no new definitions or sources on historical targets.
add_library(dxgi_b2v11 SHARED ${COMMON_SOURCES}
    core/telemetry_catalog.cpp core/telemetry_resolver.cpp
    core/telemetry_memory.cpp core/telemetry_identity.cpp
    modules/telemetry_service.cpp ui/panels_telemetry.cpp
    core/performance_types.cpp modules/performance_service.cpp modules/performance_nvml.cpp ui/panels_performance.cpp)
target_include_directories(dxgi_b2v11 PRIVATE ${COMMON_INCLUDES})
target_sources(dxgi_b2v11 PRIVATE "${GEN_DIR}/proxy.def")
target_compile_definitions(dxgi_b2v11 PRIVATE
    NFSMOD_QUIET_INPUT NFSMOD_TELEMETRY NFSMOD_FPS_HUD NFSMOD_HARDWARE_HUD
    NFSMOD_VERSAO_STR="b2v11" NFSMOD_ALVO_STR="B2V11"
    UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(dxgi_b2v11 PRIVATE ${CXX_FLAGS})
target_link_libraries(dxgi_b2v11 PRIVATE d3d11 dxguid bcrypt psapi pdh wbemuuid ole32 oleaut32)
set_target_properties(dxgi_b2v11 PROPERTIES OUTPUT_NAME "dxgi"
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_CURRENT_SOURCE_DIR}/build/B2V11")

# Experimental F7 diagnostics isolated from the installed hardware build.
add_library(dxgi_b2v12_esp SHARED ${COMMON_SOURCES}
    core/telemetry_catalog.cpp core/telemetry_resolver.cpp
    core/telemetry_memory.cpp core/telemetry_identity.cpp
    modules/telemetry_service.cpp ui/panels_telemetry.cpp
    core/performance_types.cpp modules/performance_service.cpp
    modules/performance_nvml.cpp ui/panels_performance.cpp ui/panels_esp.cpp)
target_include_directories(dxgi_b2v12_esp PRIVATE ${COMMON_INCLUDES})
target_sources(dxgi_b2v12_esp PRIVATE "${GEN_DIR}/proxy.def")
target_compile_definitions(dxgi_b2v12_esp PRIVATE
    NFSMOD_QUIET_INPUT NFSMOD_TELEMETRY NFSMOD_FPS_HUD NFSMOD_HARDWARE_HUD NFSMOD_ESP_TEST
    NFSMOD_VERSAO_STR="b2v12-esp-test" NFSMOD_ALVO_STR="B2V12_ESP"
    UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(dxgi_b2v12_esp PRIVATE ${CXX_FLAGS})
target_link_libraries(dxgi_b2v12_esp PRIVATE d3d11 dxguid bcrypt psapi pdh wbemuuid ole32 oleaut32)
set_target_properties(dxgi_b2v12_esp PROPERTIES OUTPUT_NAME "dxgi"
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_CURRENT_SOURCE_DIR}/build/B2V12_ESP")

# Geometry reader and point renderer; historical F7 diagnostics remain isolated.
set(B2V13_SOURCES ${COMMON_SOURCES}
    core/telemetry_catalog.cpp core/telemetry_resolver.cpp
    core/telemetry_memory.cpp core/telemetry_identity.cpp
    modules/telemetry_service.cpp ui/panels_telemetry.cpp
    core/performance_types.cpp modules/performance_service.cpp
    modules/performance_nvml.cpp ui/panels_performance.cpp
    modules/esp_service.cpp ui/panels_esp_live.cpp)
add_library(dxgi_b2v13_esp SHARED ${B2V13_SOURCES})
target_include_directories(dxgi_b2v13_esp PRIVATE ${COMMON_INCLUDES})
target_sources(dxgi_b2v13_esp PRIVATE "${GEN_DIR}/proxy.def")
target_compile_definitions(dxgi_b2v13_esp PRIVATE
    NFSMOD_QUIET_INPUT NFSMOD_TELEMETRY NFSMOD_FPS_HUD NFSMOD_HARDWARE_HUD
    NFSMOD_ESP_TEST NFSMOD_ESP_LIVE
    NFSMOD_VERSAO_STR="b2v13.18-esp-proximity-radar" NFSMOD_ALVO_STR="B2V13_ESP"
    UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(dxgi_b2v13_esp PRIVATE ${CXX_FLAGS})
target_link_libraries(dxgi_b2v13_esp PRIVATE d3d11 dxguid bcrypt psapi pdh wbemuuid ole32 oleaut32)
set_target_properties(dxgi_b2v13_esp PROPERTIES OUTPUT_NAME "dxgi"
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_CURRENT_SOURCE_DIR}/build/B2V13_ESP")

add_library(dxgi_lan SHARED EXCLUDE_FROM_ALL ${B2V13_SOURCES} modules/lan_race.cpp "${GEN_DIR}/proxy.def")
target_include_directories(dxgi_lan PRIVATE ${COMMON_INCLUDES})
target_compile_definitions(dxgi_lan PRIVATE
    NFSMOD_QUIET_INPUT NFSMOD_TELEMETRY NFSMOD_FPS_HUD NFSMOD_HARDWARE_HUD
    NFSMOD_ESP_TEST NFSMOD_ESP_LIVE NFSMOD_LAN
    NFSMOD_VERSAO_STR="b2v15.90-lan-alpha" NFSMOD_ALVO_STR="B2V13_LAN"
    UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(dxgi_lan PRIVATE ${CXX_FLAGS})
target_link_libraries(dxgi_lan PRIVATE d3d11 dxguid bcrypt psapi pdh wbemuuid ole32 oleaut32 ws2_32 iphlpapi winhttp)
set_target_properties(dxgi_lan PROPERTIES OUTPUT_NAME "dxgi"
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_CURRENT_SOURCE_DIR}/build/LAN_1590")

add_executable(test_lan_race EXCLUDE_FROM_ALL tools/test_lan_race.cpp modules/lan_race.cpp)
target_compile_options(test_lan_race PRIVATE ${CXX_FLAGS} /UNDEBUG)
target_link_libraries(test_lan_race PRIVATE ws2_32 iphlpapi)

add_executable(test_vehicle_session EXCLUDE_FROM_ALL tests/test_vehicle_session.cpp)
target_compile_options(test_vehicle_session PRIVATE ${CXX_FLAGS} /UNDEBUG)

add_executable(test_speed_kmh EXCLUDE_FROM_ALL tools/test_speed_kmh.cpp)
target_compile_definitions(test_speed_kmh PRIVATE NFSMOD_VERSAO_STR="test" UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_compile_options(test_speed_kmh PRIVATE ${CXX_FLAGS} /UNDEBUG)
