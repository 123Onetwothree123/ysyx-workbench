cmake_minimum_required(VERSION 3.21)

set(PRJ_DIR   ${CMAKE_CURRENT_SOURCE_DIR})
set(SRC_DIR   ${PRJ_DIR}/src)
set(BLD_DIR   ${CMAKE_CURRENT_BINARY_DIR})

# 固定默认参数；可通过 cmake -D 覆盖。
set(CACHE_BLOCK_SIZE 4 CACHE STRING "Cache block size")
set(CACHE_NUM_BLOCKS 16 CACHE STRING "Cache block count")
set(CACHE_WAYS 1 CACHE STRING "Cache associativity")
set(REPL_POLICY 0 CACHE STRING "0=FIFO, 1=LRU, 2=Random")
set(RUN_MODE 0 CACHE STRING "0=manual, 1=DSE")
set(STDLIB_LIBCXX OFF CACHE BOOL "Use libc++ with Clang")

project(cachesim LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CXX_FLAGS -std=c++26 -O2)
set(LD_FLAGS)

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    set(IS_CLANG TRUE)
else()
    set(IS_CLANG FALSE)
    list(APPEND CXX_FLAGS -fmodules)
endif()

if(IS_CLANG AND STDLIB_LIBCXX)
    list(APPEND CXX_FLAGS -stdlib=libc++)
    list(APPEND LD_FLAGS -stdlib=libc++)
endif()

list(APPEND CXX_FLAGS
    -DCACHE_BLOCK_SIZE=${CACHE_BLOCK_SIZE}
    -DCACHE_NUM_BLOCKS=${CACHE_NUM_BLOCKS}
    -DCACHE_WAYS=${CACHE_WAYS}
    -DCACHE_REPL_POLICY=${REPL_POLICY}
    -DRUN_MODE=${RUN_MODE}
    -DCACHESIM_DIR=\"${PRJ_DIR}\"
)

# 标准库模块源: 按编译器+标准库选择
#   GCC                        → libstdc++ 的 bits/std.cc
#   Clang + libstdc++          → libstdc++ 的 bits/std.cc
#   Clang + libc++ (LLVM)      → libc++ 自带 std.cppm (/usr/share/libc++/v1/)
set(STD_MODULE_OBJ ${BLD_DIR}/std_module.o)

if(IS_CLANG AND STDLIB_LIBCXX)
    # 使用 libc++ 的 std.cppm
    set(STD_MODULE_SRC /usr/share/libc++/v1/std.cppm)
    set(PCM_DIR ${BLD_DIR}/pcm_cache)
    set(STD_PCM ${PCM_DIR}/std.pcm)

    add_custom_command(
        OUTPUT ${STD_PCM}
        COMMAND ${CMAKE_COMMAND} -E make_directory ${PCM_DIR}
        COMMAND ${CMAKE_CXX_COMPILER} -std=c++26 -stdlib=libc++
            -x c++-module --precompile ${STD_MODULE_SRC} -o ${STD_PCM}
        DEPENDS ${STD_MODULE_SRC}
        COMMENT "预编译 std.pcm (Clang+libc++)"
    )
    add_custom_command(
        OUTPUT ${STD_MODULE_OBJ}
        COMMAND ${CMAKE_CXX_COMPILER} -std=c++26 -stdlib=libc++
            -c ${STD_PCM} -o ${STD_MODULE_OBJ}
        DEPENDS ${STD_PCM}
        COMMENT "编译 std_module.o (libc++)"
    )
else()
    file(GLOB STD_MODULE_SRC_LIST "/usr/include/c++/*/bits/std.cc")
    list(GET STD_MODULE_SRC_LIST 0 STD_MODULE_SRC)

    if(IS_CLANG)
        set(PCM_DIR ${BLD_DIR}/pcm_cache)
        set(STD_PCM ${PCM_DIR}/std.pcm)
        add_custom_command(
            OUTPUT ${STD_PCM}
            COMMAND ${CMAKE_COMMAND} -E make_directory ${PCM_DIR}
            COMMAND ${CMAKE_CXX_COMPILER} -std=c++26
                -x c++-module --precompile ${STD_MODULE_SRC} -o ${STD_PCM}
            DEPENDS ${STD_MODULE_SRC}
            COMMENT "预编译 std.pcm (Clang+libstdc++)"
        )
        add_custom_command(
            OUTPUT ${STD_MODULE_OBJ}
            COMMAND ${CMAKE_CXX_COMPILER} -std=c++26
                -c ${STD_PCM} -o ${STD_MODULE_OBJ}
            DEPENDS ${STD_PCM}
            COMMENT "编译 std_module.o (libstdc++)"
        )
    else()
        set(PCM_DIR)
        add_custom_command(
            OUTPUT ${STD_MODULE_OBJ}
            COMMAND ${CMAKE_CXX_COMPILER} ${CXX_FLAGS}
                -x c++ -c ${STD_MODULE_SRC} -o ${STD_MODULE_OBJ}
            DEPENDS ${STD_MODULE_SRC}
            COMMENT "编译 std 模块 (GCC)"
        )
    endif()
endif()

# 用户模块
set(COMMON_MODULES Math CLIOptions TraceLineReader CSVEscape CSVResult DseRunner ThreadPool)
set(IXX_SRCS
    ${SRC_DIR}/types.ixx
    ${SRC_DIR}/cache.ixx
    ${SRC_DIR}/trace.ixx
    ${SRC_DIR}/stats.ixx
    ${SRC_DIR}/dse.ixx
    ${PRJ_DIR}/../common/Math.ixx
    ${PRJ_DIR}/../common/CLIOptions.ixx
    ${PRJ_DIR}/../common/TraceLineReader.ixx
    ${PRJ_DIR}/../common/CSVEscape.ixx
    ${PRJ_DIR}/../common/CSVResult.ixx
    ${PRJ_DIR}/../common/DseRunner.ixx
    ${PRJ_DIR}/../common/ThreadPool.ixx
)

set(CPP_SRCS
    ${SRC_DIR}/main.cpp
    ${SRC_DIR}/cache.cpp
    ${SRC_DIR}/trace.cpp
    ${SRC_DIR}/stats.cpp
    ${SRC_DIR}/dse.cpp
)

# 提取模块导出名: "export module foo;" → "foo"
function(get_module_name ixx_file out_var)
    file(READ ${ixx_file} content)
    string(REGEX MATCH "export module ([a-zA-Z0-9_]+)" _ ${content})
    if(CMAKE_MATCH_1)
        set(${out_var} "${CMAKE_MATCH_1}" PARENT_SCOPE)
    else()
        set(${out_var} "" PARENT_SCOPE)
    endif()
endfunction()

set(MODULE_OBJS "")

foreach(IXX_SRC ${IXX_SRCS})
    get_filename_component(IXX_NAME ${IXX_SRC} NAME_WE)
    get_module_name(${IXX_SRC} MOD_NAME)
    set(MODULE_OBJ ${BLD_DIR}/${MOD_NAME}.ixx.o)
    list(APPEND MODULE_OBJS ${MODULE_OBJ})

    if(IS_CLANG)
        set(MOD_PCM ${PCM_DIR}/${MOD_NAME}.pcm)

        # 依赖：types.pcm 必须先于 trace/cache/stats/dse；trace/cache 先于 dse
        set(PCM_DEPS ${STD_PCM})
        if(MOD_NAME IN_LIST COMMON_MODULES)
            if(MOD_NAME STREQUAL "CSVResult")
                list(APPEND PCM_DEPS ${PCM_DIR}/CSVEscape.pcm)
            elseif(MOD_NAME STREQUAL "DseRunner")
                list(APPEND PCM_DEPS ${PCM_DIR}/CSVResult.pcm ${PCM_DIR}/ThreadPool.pcm)
            endif()
        else()
            foreach(COMMON_MODULE ${COMMON_MODULES})
                list(APPEND PCM_DEPS ${PCM_DIR}/${COMMON_MODULE}.pcm)
            endforeach()
        endif()
        if(MOD_NAME STREQUAL "trace" OR MOD_NAME STREQUAL "cache"
           OR MOD_NAME STREQUAL "stats" OR MOD_NAME STREQUAL "dse")
            list(APPEND PCM_DEPS ${PCM_DIR}/types.pcm)
        endif()
        if(MOD_NAME STREQUAL "dse")
            list(APPEND PCM_DEPS ${PCM_DIR}/trace.pcm ${PCM_DIR}/cache.pcm)
        endif()

        add_custom_command(
            OUTPUT ${MOD_PCM}
            COMMAND ${CMAKE_CXX_COMPILER} ${CXX_FLAGS}
                -fprebuilt-module-path=${PCM_DIR} -Wno-reserved-module-identifier
                -x c++-module --precompile ${IXX_SRC} -o ${MOD_PCM}
            DEPENDS ${IXX_SRC} ${PCM_DEPS}
            COMMENT "预编译模块 ${MOD_NAME}"
        )
        add_custom_command(
            OUTPUT ${MODULE_OBJ}
            COMMAND ${CMAKE_CXX_COMPILER} ${CXX_FLAGS}
                -fprebuilt-module-path=${PCM_DIR}
                -c ${MOD_PCM} -o ${MODULE_OBJ}
            DEPENDS ${MOD_PCM}
            COMMENT "编译模块 ${MOD_NAME}.o"
        )
    else()
        # GCC: 依赖顺序
        set(IXX_DEPS ${IXX_SRC} ${STD_MODULE_OBJ})
        if(MOD_NAME IN_LIST COMMON_MODULES)
            if(MOD_NAME STREQUAL "CSVResult")
                list(APPEND IXX_DEPS ${BLD_DIR}/CSVEscape.ixx.o)
            elseif(MOD_NAME STREQUAL "DseRunner")
                list(APPEND IXX_DEPS ${BLD_DIR}/CSVResult.ixx.o ${BLD_DIR}/ThreadPool.ixx.o)
            endif()
        else()
            foreach(COMMON_MODULE ${COMMON_MODULES})
                list(APPEND IXX_DEPS ${BLD_DIR}/${COMMON_MODULE}.ixx.o)
            endforeach()
        endif()
        if(MOD_NAME STREQUAL "trace" OR MOD_NAME STREQUAL "cache"
           OR MOD_NAME STREQUAL "stats" OR MOD_NAME STREQUAL "dse")
            list(APPEND IXX_DEPS ${BLD_DIR}/types.ixx.o)
        endif()
        if(MOD_NAME STREQUAL "dse")
            list(APPEND IXX_DEPS ${BLD_DIR}/trace.ixx.o ${BLD_DIR}/cache.ixx.o)
        endif()

        add_custom_command(
            OUTPUT ${MODULE_OBJ}
            COMMAND ${CMAKE_CXX_COMPILER} ${CXX_FLAGS}
                -x c++ -c ${IXX_SRC} -o ${MODULE_OBJ}
            DEPENDS ${IXX_DEPS}
            WORKING_DIRECTORY ${BLD_DIR}
            COMMENT "编译模块 ${IXX_NAME}"
        )
    endif()
endforeach()

# 可执行文件（.cpp 由 CMake 编译, .ixx 模块对象由自定义命令提供）
add_executable(cachesim ${CPP_SRCS} ${MODULE_OBJS} ${STD_MODULE_OBJ})

target_compile_options(cachesim PRIVATE ${CXX_FLAGS})
target_include_directories(cachesim PRIVATE ${PRJ_DIR}/..)
# main.cpp 在全局模块片段里 include 公共头，GCC 会告警
if(NOT IS_CLANG)
    target_compile_options(cachesim PRIVATE -Wno-global-module)
endif()

foreach(CPP_FILE ${CPP_SRCS})
    set_source_files_properties(${CPP_FILE} PROPERTIES
        OBJECT_DEPENDS "${MODULE_OBJS};${STD_MODULE_OBJ}"
    )
endforeach()

if(IS_CLANG)
    target_compile_options(cachesim PRIVATE -fprebuilt-module-path=${PCM_DIR})
endif()
if(LD_FLAGS)
    target_link_options(cachesim PRIVATE ${LD_FLAGS})
endif()
if(IS_CLANG AND STDLIB_LIBCXX)
    # libc++: 显式链接 libc++ 与 libc++abi
    target_link_libraries(cachesim PRIVATE c++ c++abi)
endif()
