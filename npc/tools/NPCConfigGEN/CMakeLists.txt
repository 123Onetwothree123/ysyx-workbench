cmake_minimum_required(VERSION 3.28)
project(NPCConfigGenerator LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)
set(CMAKE_CXX_SCAN_FOR_MODULES ON)

if(NOT CMAKE_GENERATOR MATCHES "Ninja")
    message(FATAL_ERROR "NPCConfigGenerator requires the Ninja generator")
endif()

set(NPC_CONFIG_GEN_SOURCES
    main.cpp
    io.cpp
    dic_arch_counter.cpp
    JsonConfig/board.cpp
    JsonConfig/format.cpp
    JsonConfig/parser.cpp
    DeriveConfig/derive.cpp
    DeriveConfig/helpers.cpp
    ModuleConfig/digest.cpp
    ModuleConfig/render.cpp
    TypedConfig/cpu.cpp
    TypedConfig/debug.cpp
    TypedConfig/fpga.cpp
    TypedConfig/mmu.cpp
    TypedConfig/platform.cpp
    TypedConfig/render.cpp
)

add_executable(NPCConfigGenerator ${NPC_CONFIG_GEN_SOURCES})
target_sources(NPCConfigGenerator PRIVATE
    FILE_SET CXX_MODULES
    BASE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}
    FILES npc.configgen.ixx
)
# Generated from the same schema as Kconfig.  It is committed so a fresh
# checkout can build the tools before the first configuration run.
target_include_directories(NPCConfigGenerator PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../../params/generated
)
# CMake 3.30+ 自带 import std 支持；更老的版本用项目提供的 std 模块。
if(CMAKE_VERSION VERSION_LESS 3.30)
    include(${CMAKE_CURRENT_SOURCE_DIR}/../cmake/NPCStdModule.cmake)
    npc_add_std_module(NPCConfigGenerator)
endif()
target_compile_options(NPCConfigGenerator PRIVATE -Wall -Wextra)
set_target_properties(NPCConfigGenerator PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
)
