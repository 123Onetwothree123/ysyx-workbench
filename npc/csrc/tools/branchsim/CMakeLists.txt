cmake_minimum_required(VERSION 3.21)

set(PRJ_DIR   ${CMAKE_CURRENT_SOURCE_DIR})
set(SRC_DIR   ${PRJ_DIR}/src)
set(BLD_DIR   ${CMAKE_CURRENT_BINARY_DIR})

# 固定默认参数；可通过 cmake -D 覆盖。
set(BTB_BITS 4 CACHE STRING "BTB index bits")
set(BTB_WAYS 1 CACHE STRING "BTB associativity")
set(JAL_BTB_BITS 4 CACHE STRING "JAL BTB index bits")
set(JAL_BTB_WAYS 1 CACHE STRING "JAL BTB associativity")
set(RAS_BITS 4 CACHE STRING "RAS depth bits")
set(RUN_MODE 0 CACHE STRING "0=manual, 1=DSE")
set(STDLIB_LIBCXX OFF CACHE BOOL "Use libc++ with Clang")

project(branchsim LANGUAGES CXX)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CXX_FLAGS -std=c++26 -O2)
set(LD_FLAGS)

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    set(IS_CLANG TRUE)
else()
    set(IS_CLANG FALSE)
endif()

if(IS_CLANG AND STDLIB_LIBCXX)
    list(APPEND CXX_FLAGS -stdlib=libc++)
    list(APPEND LD_FLAGS -stdlib=libc++)
endif()

list(APPEND CXX_FLAGS
    -DBTB_BITS=${BTB_BITS}
    -DBTB_WAYS=${BTB_WAYS}
    -DJAL_BTB_BITS=${JAL_BTB_BITS}
    -DJAL_BTB_WAYS=${JAL_BTB_WAYS}
    -DRAS_BITS=${RAS_BITS}
    -DRUN_MODE=${RUN_MODE}
    -DBRANCHSIM_DIR=\"${PRJ_DIR}\"
)

# GCC 需要 -fmodules 才能使用 import std
if(NOT IS_CLANG)
    list(APPEND CXX_FLAGS -fmodules)
endif()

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
    set(STDXX_FLAGS -stdlib=libc++)

    add_custom_command(
        OUTPUT ${STD_PCM}
        COMMAND ${CMAKE_COMMAND} -E make_directory ${PCM_DIR}
        COMMAND ${CMAKE_CXX_COMPILER} -std=c++26 ${STDXX_FLAGS}
            -x c++-module --precompile ${STD_MODULE_SRC} -o ${STD_PCM}
        DEPENDS ${STD_MODULE_SRC}
        COMMENT "预编译 std.pcm (Clang+libc++)"
    )
    add_custom_command(
        OUTPUT ${STD_MODULE_OBJ}
        COMMAND ${CMAKE_CXX_COMPILER} -std=c++26 ${STDXX_FLAGS}
            -c ${STD_PCM} -o ${STD_MODULE_OBJ}
        DEPENDS ${STD_PCM}
        COMMENT "编译 std_module.o (libc++)"
    )
else()
    # GCC 或 Clang+libstdc++: 统一用 libstdc++ 的 bits/std.cc
    file(GLOB STD_MODULE_SRC_LIST "/usr/include/c++/*/bits/std.cc")
    list(GET STD_MODULE_SRC_LIST 0 STD_MODULE_SRC)
    set(STDXX_FLAGS)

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
        add_custom_command(
            OUTPUT ${STD_MODULE_OBJ}
            COMMAND ${CMAKE_CXX_COMPILER} ${CXX_FLAGS}
                -x c++ -c ${STD_MODULE_SRC} -o ${STD_MODULE_OBJ}
            DEPENDS ${STD_MODULE_SRC}
            COMMENT "编译 std 模块 (GCC)"
        )
    endif()
endif()

# 用户模块 (.ixx)；common 下的共享模块也参与本 target 的模块图。
file(GLOB IXX_SRCS ${SRC_DIR}/*.ixx ${PRJ_DIR}/../common/*.ixx)
set(COMMON_MODULES Math CLIOptions TraceLineReader CSVEscape CSVResult DseRunner ThreadPool)
set(MODULE_OBJS "")

if(IXX_SRCS)
    if(IS_CLANG)
        set(IXX_PCM_DIR ${BLD_DIR}/pcm_cache)
        file(MAKE_DIRECTORY ${IXX_PCM_DIR})
    endif()

    foreach(IXX_SRC ${IXX_SRCS})
        get_filename_component(IXX_NAME ${IXX_SRC} NAME_WE)
        set(MOD_OBJ ${BLD_DIR}/${IXX_NAME}.ixx.o)
        list(APPEND MODULE_OBJS ${MOD_OBJ})

        if(IS_CLANG)
            set(MOD_PCM ${IXX_PCM_DIR}/${IXX_NAME}.pcm)
            set(PCM_DEPS ${STD_PCM})
            if(IXX_NAME IN_LIST COMMON_MODULES)
                if(IXX_NAME STREQUAL "CSVResult")
                    list(APPEND PCM_DEPS ${IXX_PCM_DIR}/CSVEscape.pcm)
                elseif(IXX_NAME STREQUAL "DseRunner")
                    list(APPEND PCM_DEPS ${IXX_PCM_DIR}/CSVResult.pcm ${IXX_PCM_DIR}/ThreadPool.pcm)
                endif()
            else()
                foreach(COMMON_MODULE ${COMMON_MODULES})
                    list(APPEND PCM_DEPS ${IXX_PCM_DIR}/${COMMON_MODULE}.pcm)
                endforeach()
            endif()
            if(IXX_NAME STREQUAL "AlwaysJump")
                list(APPEND PCM_DEPS ${IXX_PCM_DIR}/BPAlgorithmBase.pcm ${IXX_PCM_DIR}/BPConfig.pcm ${IXX_PCM_DIR}/BranchRecord.pcm)
            elseif(IXX_NAME STREQUAL "BPAlgorithmBase")
                list(APPEND PCM_DEPS ${IXX_PCM_DIR}/BTB.pcm ${IXX_PCM_DIR}/BPConfig.pcm ${IXX_PCM_DIR}/BranchRecord.pcm)
            elseif(IXX_NAME STREQUAL "BPAlgorithmsType")
                list(APPEND PCM_DEPS ${IXX_PCM_DIR}/BPAlgorithmBase.pcm ${IXX_PCM_DIR}/AlwaysJump.pcm ${IXX_PCM_DIR}/BTFN.pcm ${IXX_PCM_DIR}/BTFNSharedJal.pcm ${IXX_PCM_DIR}/BTFNSplitJal.pcm ${IXX_PCM_DIR}/BTFNSplitJalRAS.pcm ${IXX_PCM_DIR}/BTB.pcm ${IXX_PCM_DIR}/BPConfig.pcm)
            elseif(IXX_NAME STREQUAL "BTB")
                list(APPEND PCM_DEPS ${IXX_PCM_DIR}/BPConfig.pcm ${IXX_PCM_DIR}/BranchRecord.pcm)
            elseif(IXX_NAME STREQUAL "BTFN" OR IXX_NAME STREQUAL "BTFNSharedJal" OR IXX_NAME STREQUAL "BTFNSplitJal")
                list(APPEND PCM_DEPS ${IXX_PCM_DIR}/BPAlgorithmBase.pcm ${IXX_PCM_DIR}/BPConfig.pcm ${IXX_PCM_DIR}/BranchRecord.pcm)
            elseif(IXX_NAME STREQUAL "BTFNSplitJalRAS")
                list(APPEND PCM_DEPS ${IXX_PCM_DIR}/BPAlgorithmBase.pcm ${IXX_PCM_DIR}/BPConfig.pcm ${IXX_PCM_DIR}/BranchRecord.pcm ${IXX_PCM_DIR}/BTB.pcm ${IXX_PCM_DIR}/RAS.pcm)
            elseif(IXX_NAME STREQUAL "BTraceReader")
                list(APPEND PCM_DEPS ${IXX_PCM_DIR}/BranchRecord.pcm)
            elseif(IXX_NAME STREQUAL "RAS")
                list(APPEND PCM_DEPS ${IXX_PCM_DIR}/BranchRecord.pcm)
            elseif(IXX_NAME STREQUAL "Run")
                list(APPEND PCM_DEPS ${IXX_PCM_DIR}/BPAlgorithmBase.pcm ${IXX_PCM_DIR}/BPAlgorithmsType.pcm ${IXX_PCM_DIR}/BranchRecord.pcm ${IXX_PCM_DIR}/stats.pcm)
            elseif(IXX_NAME STREQUAL "dse")
                list(APPEND PCM_DEPS ${IXX_PCM_DIR}/BranchRecord.pcm ${IXX_PCM_DIR}/stats.pcm)
            endif()
            add_custom_command(
                OUTPUT ${MOD_PCM}
                COMMAND ${CMAKE_CXX_COMPILER} ${CXX_FLAGS}
                    -fprebuilt-module-path=${PCM_DIR} -Wno-reserved-module-identifier
                    -x c++-module --precompile ${IXX_SRC} -o ${MOD_PCM}
                DEPENDS ${IXX_SRC} ${PCM_DEPS}
                COMMENT "预编译模块 ${IXX_NAME}"
            )
            add_custom_command(
                OUTPUT ${MOD_OBJ}
                COMMAND ${CMAKE_CXX_COMPILER} ${CXX_FLAGS}
                    -fprebuilt-module-path=${IXX_PCM_DIR}
                    -c ${MOD_PCM} -o ${MOD_OBJ}
                DEPENDS ${MOD_PCM}
                COMMENT "编译模块 ${IXX_NAME}.o"
            )
        else()
            # GCC: 显式声明模块间依赖, 保证被 import 的模块先编译
            #   依赖链: BPConfig/BranchRecord → BTB → BPAlgorithmBase → 各算法 → BPAlgorithmsType
            #            BranchRecord → BTraceReader/RAS
            set(IXX_DEPS ${IXX_SRC} ${STD_MODULE_OBJ})
            if(IXX_NAME IN_LIST COMMON_MODULES)
                if(IXX_NAME STREQUAL "CSVResult")
                    list(APPEND IXX_DEPS ${BLD_DIR}/CSVEscape.ixx.o)
                elseif(IXX_NAME STREQUAL "DseRunner")
                    list(APPEND IXX_DEPS ${BLD_DIR}/CSVResult.ixx.o ${BLD_DIR}/ThreadPool.ixx.o)
                endif()
            else()
                foreach(COMMON_MODULE ${COMMON_MODULES})
                    list(APPEND IXX_DEPS ${BLD_DIR}/${COMMON_MODULE}.ixx.o)
                endforeach()
            endif()
            if(IXX_NAME STREQUAL "RAS")
                list(APPEND IXX_DEPS ${BLD_DIR}/BranchRecord.ixx.o)
            endif()
            if(IXX_NAME STREQUAL "BTB")
                list(APPEND IXX_DEPS ${BLD_DIR}/BPConfig.ixx.o ${BLD_DIR}/BranchRecord.ixx.o)
            endif()
            if(IXX_NAME STREQUAL "BPAlgorithmBase")
                list(APPEND IXX_DEPS ${BLD_DIR}/BTB.ixx.o ${BLD_DIR}/BPConfig.ixx.o ${BLD_DIR}/BranchRecord.ixx.o)
            endif()
            if(IXX_NAME STREQUAL "AlwaysJump" OR IXX_NAME STREQUAL "BTFN")
                list(APPEND IXX_DEPS ${BLD_DIR}/BPAlgorithmBase.ixx.o ${BLD_DIR}/BranchRecord.ixx.o)
            endif()
            if(IXX_NAME STREQUAL "BTFNSharedJal" OR IXX_NAME STREQUAL "BTFNSplitJal")
                list(APPEND IXX_DEPS ${BLD_DIR}/BPAlgorithmBase.ixx.o ${BLD_DIR}/BranchRecord.ixx.o ${BLD_DIR}/BTB.ixx.o ${BLD_DIR}/BPConfig.ixx.o)
            endif()
            if(IXX_NAME STREQUAL "BTFNSplitJalRAS")
                list(APPEND IXX_DEPS ${BLD_DIR}/BPAlgorithmBase.ixx.o ${BLD_DIR}/BranchRecord.ixx.o ${BLD_DIR}/BTB.ixx.o ${BLD_DIR}/BPConfig.ixx.o ${BLD_DIR}/RAS.ixx.o)
            endif()
            if(IXX_NAME STREQUAL "BPAlgorithmsType")
                list(APPEND IXX_DEPS ${BLD_DIR}/BPAlgorithmBase.ixx.o ${BLD_DIR}/AlwaysJump.ixx.o ${BLD_DIR}/BTFN.ixx.o ${BLD_DIR}/BTFNSharedJal.ixx.o ${BLD_DIR}/BTFNSplitJal.ixx.o ${BLD_DIR}/BTFNSplitJalRAS.ixx.o)
            endif()
            if(IXX_NAME STREQUAL "BTraceReader")
                list(APPEND IXX_DEPS ${BLD_DIR}/BranchRecord.ixx.o)
            endif()
            if(IXX_NAME STREQUAL "Run")
                list(APPEND IXX_DEPS ${BLD_DIR}/BPAlgorithmsType.ixx.o ${BLD_DIR}/BPAlgorithmBase.ixx.o ${BLD_DIR}/BranchRecord.ixx.o ${BLD_DIR}/stats.ixx.o)
            endif()
            if(IXX_NAME STREQUAL "dse")
                list(APPEND IXX_DEPS ${BLD_DIR}/BPConfig.ixx.o ${BLD_DIR}/BPAlgorithmsType.ixx.o ${BLD_DIR}/BPAlgorithmBase.ixx.o ${BLD_DIR}/BranchRecord.ixx.o ${BLD_DIR}/Run.ixx.o ${BLD_DIR}/stats.ixx.o)
            endif()
            add_custom_command(
                OUTPUT ${MOD_OBJ}
                COMMAND ${CMAKE_CXX_COMPILER} ${CXX_FLAGS}
                    -x c++ -c ${IXX_SRC} -o ${MOD_OBJ}
                DEPENDS ${IXX_DEPS}
                WORKING_DIRECTORY ${BLD_DIR}
                COMMENT "编译模块 ${IXX_NAME}"
            )
        endif()
    endforeach()
endif()

# 应用源文件
file(GLOB CPP_SRCS ${SRC_DIR}/*.cpp)

add_executable(branchsim ${CPP_SRCS} ${MODULE_OBJS} ${STD_MODULE_OBJ})
target_compile_options(branchsim PRIVATE ${CXX_FLAGS})
target_include_directories(branchsim PRIVATE ${PRJ_DIR}/..)
# main.cpp 在全局模块片段里 include 公共头，GCC 会告警
if(NOT IS_CLANG)
    target_compile_options(branchsim PRIVATE -Wno-global-module)
endif()

# 让依赖模块的 .cpp 在模块对象之后编译
foreach(CPP_FILE ${CPP_SRCS})
    set_source_files_properties(${CPP_FILE} PROPERTIES
        OBJECT_DEPENDS "${MODULE_OBJS};${STD_MODULE_OBJ}"
    )
endforeach()

if(IS_CLANG)
    target_compile_options(branchsim PRIVATE -fprebuilt-module-path=${IXX_PCM_DIR};${PCM_DIR})
endif()
if(LD_FLAGS)
    target_link_options(branchsim PRIVATE ${LD_FLAGS})
endif()
if(IS_CLANG AND STDLIB_LIBCXX)
    target_link_libraries(branchsim PRIVATE c++ c++abi)
endif()