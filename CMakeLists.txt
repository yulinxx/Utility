cmake_minimum_required(VERSION 4.3)

# ============================================================================
# Utility —— 独立构建入口
# ============================================================================
# 集成构建：根 CMakeLists.txt → add_subdirectory(Utility/Utility)（内层）。
# 独立构建：本文件提供 project() 与环境配置，把 Utility 单独拉出来开发 / 跑测试。
#
# 三条设计约束同时成立：
#
#   1) 复用仓库统一配置，不自己手搓一套，避免与主工程漂移：
#        ../Config.cmake               —— vcpkg / Qt 路径、MSVC 运行库、模块开关
#        ../CMake/StandaloneInit.cmake —— APR_ROOT、编译选项、GTest 查找、兄弟模块拉入
#      与 FileIO / Log / License / Nesting 的独立入口保持同一套写法。
#
#   2) Utility 是全仓最底层的叶子模块（只依赖 BS::thread_pool / Threads 和少量系统 API），
#      没有兄弟 DLL 需要拉入，可脱离主程序单独编译。
#
#   3) 测试由内层 Utility/Utility/CMakeLists.txt 在 BUILD_TESTS=ON 时挂载，
#      本文件不得重复 add_subdirectory(Test)，否则 target 重定义。
#
# 用法：
#   cmake -S Utility -B Utility/build
#   cmake --build Utility/build --config Release
#   ctest --test-dir Utility/build -C Release
#   cmake -S Utility -B Utility/build -DBUILD_TESTS=OFF   # 只编库、不编测试
#   cmake -S Utility -B Utility/build -DBUILD_UTILITY_EXAMPLE=OFF # 不编示例
# ============================================================================

# Utility 不依赖 Qt；独立构建允许在未安装 Qt 的环境中配置。
# 主产品构建仍由根 Config.cmake 保持原有的 Qt 必需检查。
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR AND NOT DEFINED APR_ALLOW_MISSING_QT)
    set(APR_ALLOW_MISSING_QT ON)
endif()

include(${CMAKE_CURRENT_LIST_DIR}/../Config.cmake)
include(${CMAKE_CURRENT_LIST_DIR}/../CMake/StandaloneInit.cmake)

project(AprCore
    VERSION 1.0.0
    DESCRIPTION "April CAD Core Utility Library"
    LANGUAGES CXX
)

# MSVC 的 /W4 等选项必须在 project() 之后才能正确判定编译器
apr_setup_compiler_options()

# 示例目标仅存在于独立构建（内层不负责 Example）
option(BUILD_UTILITY_EXAMPLE "Build Utility usage example" ON)

# --- 测试 -------------------------------------------------------------------
apr_only_own_tests(UTILITY)
apr_finalize_tests()

# 内层：创建 Utility DLL、挂载测试（BUILD_TESTS 时）、输出状态
add_subdirectory(Utility)

# --- 示例（独立构建专属） ---------------------------------------------------
if(BUILD_UTILITY_EXAMPLE)
    add_subdirectory(Example)
endif()

# --- 独立构建摘要 -----------------------------------------------------------
message(STATUS "")
message(STATUS "========================================")
message(STATUS "  [Standalone: ${PROJECT_NAME}]")
message(STATUS "========================================")
message(STATUS "  Version:        ${PROJECT_VERSION}")
message(STATUS "  Build Example:  ${BUILD_UTILITY_EXAMPLE}")
message(STATUS "  Output:         ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}")
message(STATUS "========================================")
message(STATUS "")
