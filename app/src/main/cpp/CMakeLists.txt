cmake_minimum_required(VERSION 3.22.1)
project(lsfg-android LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# Reach into the Linux project tree for the DXVK DXBC translator used by the
# Rust lsfg-shader crate through the minimal dxbc_c_abi.cpp shim.
set(LSFG_ROOT "${CMAKE_SOURCE_DIR}/../../../../../lsfg-vk-android")
if(NOT EXISTS "${LSFG_ROOT}/thirdparty/dxbc/CMakeLists.txt")
    message(FATAL_ERROR "Can't find lsfg-vk dxbc sources at ${LSFG_ROOT}. Did you clone the submodules?")
endif()

if(NOT ANDROID_ABI STREQUAL "arm64-v8a")
    message(FATAL_ERROR "LSFG-Android only supports arm64-v8a (got ANDROID_ABI=${ANDROID_ABI})")
endif()

# -----------------------------------------------------------------------------
# dxbc — DXVK's DXBC → SPIR-V translator.
# -----------------------------------------------------------------------------
add_subdirectory("${LSFG_ROOT}/thirdparty/dxbc" "${CMAKE_BINARY_DIR}/dxbc" EXCLUDE_FROM_ALL)

# -----------------------------------------------------------------------------
# Rust crates — complete native implementation (shader extraction/loading,
# framegen, post-processing, Vulkan probe/session/render loop, logging, NNAPI).
# arm64-v8a only; the Rust toolchain and aarch64-linux-android std must be
# installed.
# -----------------------------------------------------------------------------
set(LSFG_RUST_ROOT "${CMAKE_SOURCE_DIR}/../../../../../rust")
set(LSFG_RUST_TARGET "aarch64-linux-android")

find_program(CARGO_EXECUTABLE cargo REQUIRED)
find_program(RUSTC_EXECUTABLE rustc REQUIRED)
execute_process(COMMAND "${RUSTC_EXECUTABLE}" --print sysroot
    OUTPUT_VARIABLE LSFG_RUST_SYSROOT OUTPUT_STRIP_TRAILING_WHITESPACE)
if(NOT EXISTS "${LSFG_RUST_SYSROOT}/lib/rustlib/${LSFG_RUST_TARGET}/lib")
    message(FATAL_ERROR "Rust std for ${LSFG_RUST_TARGET} is not installed (run: rustup target add ${LSFG_RUST_TARGET})")
endif()

message(STATUS "lsfg-rust: building Rust crates for ${LSFG_RUST_TARGET}")
set(LSFG_SHADER_RUST_LIB "${LSFG_RUST_ROOT}/target/${LSFG_RUST_TARGET}/release/liblsfg_shader.a")
set(LSFG_FRAMEGEN_RUST_LIB "${LSFG_RUST_ROOT}/target/${LSFG_RUST_TARGET}/release/liblsfg_framegen.a")
set(LSFG_POSTPROCESS_RUST_LIB "${LSFG_RUST_ROOT}/target/${LSFG_RUST_TARGET}/release/liblsfg_postprocess.a")
set(LSFG_VK_PROBE_RUST_LIB "${LSFG_RUST_ROOT}/target/${LSFG_RUST_TARGET}/release/liblsfg_vk_probe.a")
set(LSFG_NNAPI_NPU_RUST_LIB "${LSFG_RUST_ROOT}/target/${LSFG_RUST_TARGET}/release/liblsfg_nnapi_npu.a")
set(LSFG_LOG_RUST_LIB "${LSFG_RUST_ROOT}/target/${LSFG_RUST_TARGET}/release/liblsfg_log.a")
set(LSFG_AHB_RUST_LIB "${LSFG_RUST_ROOT}/target/${LSFG_RUST_TARGET}/release/liblsfg_ahb.a")
set(LSFG_GPU_POST_RUST_LIB "${LSFG_RUST_ROOT}/target/${LSFG_RUST_TARGET}/release/liblsfg_gpu_postprocess.a")
set(LSFG_RENDER_UTILS_RUST_LIB "${LSFG_RUST_ROOT}/target/${LSFG_RUST_TARGET}/release/liblsfg_render_utils.a")
set(LSFG_NNAPI_POST_RUST_LIB "${LSFG_RUST_ROOT}/target/${LSFG_RUST_TARGET}/release/liblsfg_nnapi_postprocess.a")
set(LSFG_NATIVE_RUST_LIB "${LSFG_RUST_ROOT}/target/${LSFG_RUST_TARGET}/release/liblsfg_native.a")
string(TOUPPER "${LSFG_RUST_TARGET}" _RUST_TARGET_UPPER)
string(REPLACE "-" "_" _RUST_TARGET_UPPER "${_RUST_TARGET_UPPER}")
file(GLOB_RECURSE LSFG_RUST_SOURCES CONFIGURE_DEPENDS
    "${LSFG_RUST_ROOT}/lsfg-shader/src/*.rs"
    "${LSFG_RUST_ROOT}/lsfg-shader/Cargo.toml"
    "${LSFG_RUST_ROOT}/lsfg-shader/include/*.h"
    "${LSFG_RUST_ROOT}/lsfg-framegen/src/*.rs"
    "${LSFG_RUST_ROOT}/lsfg-framegen/Cargo.toml"
    "${LSFG_RUST_ROOT}/lsfg-framegen/include/*.h"
    "${LSFG_RUST_ROOT}/lsfg-postprocess/src/*.rs"
    "${LSFG_RUST_ROOT}/lsfg-postprocess/Cargo.toml"
    "${LSFG_RUST_ROOT}/lsfg-postprocess/include/*.h"
    "${LSFG_RUST_ROOT}/lsfg-vk-probe/src/*.rs"
    "${LSFG_RUST_ROOT}/lsfg-vk-probe/Cargo.toml"
    "${LSFG_RUST_ROOT}/lsfg-vk-probe/include/*.h"
    "${LSFG_RUST_ROOT}/lsfg-nnapi-npu/src/*.rs"
    "${LSFG_RUST_ROOT}/lsfg-nnapi-npu/Cargo.toml"
    "${LSFG_RUST_ROOT}/lsfg-nnapi-npu/include/*.h"
    "${LSFG_RUST_ROOT}/lsfg-log/src/*.rs"
    "${LSFG_RUST_ROOT}/lsfg-log/Cargo.toml"
    "${LSFG_RUST_ROOT}/lsfg-log/include/*.h"
    "${LSFG_RUST_ROOT}/lsfg-ahb/src/*.rs"
    "${LSFG_RUST_ROOT}/lsfg-ahb/Cargo.toml"
    "${LSFG_RUST_ROOT}/lsfg-ahb/include/*.h"
    "${LSFG_RUST_ROOT}/lsfg-gpu-postprocess/src/*.rs"
    "${LSFG_RUST_ROOT}/lsfg-gpu-postprocess/Cargo.toml"
    "${LSFG_RUST_ROOT}/lsfg-gpu-postprocess/include/*.h"
    "${CMAKE_SOURCE_DIR}/gpu_postprocess.spv"
    "${LSFG_RUST_ROOT}/lsfg-render-utils/src/*.rs"
    "${LSFG_RUST_ROOT}/lsfg-render-utils/Cargo.toml"
    "${LSFG_RUST_ROOT}/lsfg-render-utils/include/*.h"
    "${LSFG_RUST_ROOT}/lsfg-nnapi-postprocess/src/*.rs"
    "${LSFG_RUST_ROOT}/lsfg-nnapi-postprocess/Cargo.toml"
    "${LSFG_RUST_ROOT}/lsfg-nnapi-postprocess/include/*.h"
    "${LSFG_RUST_ROOT}/lsfg-native/src/*.rs"
    "${LSFG_RUST_ROOT}/lsfg-native/Cargo.toml"
    "${LSFG_RUST_ROOT}/lsfg-native/include/*.h"
    "${LSFG_RUST_ROOT}/Cargo.toml")
add_custom_command(
    OUTPUT "${LSFG_SHADER_RUST_LIB}" "${LSFG_FRAMEGEN_RUST_LIB}" "${LSFG_POSTPROCESS_RUST_LIB}" "${LSFG_VK_PROBE_RUST_LIB}" "${LSFG_NNAPI_NPU_RUST_LIB}" "${LSFG_LOG_RUST_LIB}" "${LSFG_AHB_RUST_LIB}" "${LSFG_GPU_POST_RUST_LIB}" "${LSFG_RENDER_UTILS_RUST_LIB}" "${LSFG_NNAPI_POST_RUST_LIB}" "${LSFG_NATIVE_RUST_LIB}"
    COMMAND ${CMAKE_COMMAND} -E env
        "CARGO_TARGET_${_RUST_TARGET_UPPER}_LINKER=${CMAKE_C_COMPILER}"
        "${CARGO_EXECUTABLE}" build --release --offline --manifest-path "${LSFG_RUST_ROOT}/Cargo.toml"
        -p lsfg-shader -p lsfg-framegen -p lsfg-postprocess -p lsfg-vk-probe -p lsfg-nnapi-npu -p lsfg-nnapi-postprocess -p lsfg-log -p lsfg-ahb -p lsfg-gpu-postprocess -p lsfg-render-utils -p lsfg-native --target "${LSFG_RUST_TARGET}"
    DEPENDS ${LSFG_RUST_SOURCES}
    WORKING_DIRECTORY "${LSFG_RUST_ROOT}"
    COMMENT "Building Rust crates (${LSFG_RUST_TARGET})"
    VERBATIM)
add_custom_target(lsfg-rust DEPENDS "${LSFG_SHADER_RUST_LIB}" "${LSFG_FRAMEGEN_RUST_LIB}" "${LSFG_POSTPROCESS_RUST_LIB}" "${LSFG_VK_PROBE_RUST_LIB}" "${LSFG_NNAPI_NPU_RUST_LIB}" "${LSFG_LOG_RUST_LIB}" "${LSFG_AHB_RUST_LIB}" "${LSFG_GPU_POST_RUST_LIB}" "${LSFG_RENDER_UTILS_RUST_LIB}" "${LSFG_NNAPI_POST_RUST_LIB}" "${LSFG_NATIVE_RUST_LIB}")

# -----------------------------------------------------------------------------
# lsfg-android — JNI shared library. All app code is Rust; only the third-party
# dxbc C ABI shim remains in C++.
# -----------------------------------------------------------------------------
find_library(log-lib log)
find_library(neuralnetworks-lib neuralnetworks)

add_library(lsfg-android SHARED
    dxbc_c_abi.cpp
)

add_dependencies(lsfg-android lsfg-rust)

# JNI entry points are only looked up at runtime by ART, so keep every exported
# Java_com_lsfg_android_session_NativeBridge_* symbol from the lsfg-native
# staticlib alive through -u (undefined-symbol roots) without forcing the whole
# archive (which bundles a copy of Rust std).
foreach(_jni_sym
    nativeVersion
    initCrashReporter
    extractShaders
    probeShaders
    initContext
    isNpuAvailable
    isFramegenFp16Supported
    getNpuSummary
    setOutputSurface
    pushFrame
    getGeneratedFrameCount
    getPostedFrameCount
    getUniqueCaptureCount
    isOutputStalled
    getAverageQueueMs
    getAverageLatencyMs
    getRecentPostIntervalsNs
    getProfileWindowNs
    setBypass
    setAntiArtifacts
    setVsyncPeriodNs
    setPacingParams
    setShizukuTimingEnabled
    reportShizukuTiming
    destroyContext)
    target_link_options(lsfg-android PRIVATE
        "-Wl,-u,Java_com_lsfg_android_session_NativeBridge_${_jni_sym}")
endforeach()

target_link_libraries(lsfg-android
    PRIVATE
        "${LSFG_SHADER_RUST_LIB}"
        "${LSFG_FRAMEGEN_RUST_LIB}"
        "${LSFG_POSTPROCESS_RUST_LIB}"
        "${LSFG_VK_PROBE_RUST_LIB}"
        "${LSFG_NNAPI_NPU_RUST_LIB}"
        "${LSFG_LOG_RUST_LIB}"
        "${LSFG_AHB_RUST_LIB}"
        "${LSFG_GPU_POST_RUST_LIB}"
        "${LSFG_RENDER_UTILS_RUST_LIB}"
        "${LSFG_NNAPI_POST_RUST_LIB}"
        "${LSFG_NATIVE_RUST_LIB}"
        dxbc
        ${log-lib}
        ${neuralnetworks-lib}
        android
)
