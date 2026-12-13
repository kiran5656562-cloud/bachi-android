cmake_minimum_required(VERSION 3.22)
project(bachi_android_jni LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT DEFINED BACHI_ENGINE_DIR)
    set(BACHI_ENGINE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../../../third_party/bachi-engine")
endif()
get_filename_component(BACHI_ENGINE_ABS "${BACHI_ENGINE_DIR}" ABSOLUTE)
if(NOT EXISTS "${BACHI_ENGINE_ABS}/CMakeLists.txt")
    message(FATAL_ERROR "bachi-engine source not found at: ${BACHI_ENGINE_ABS}")
endif()
set(BACHI_BUILD_CLI OFF CACHE BOOL "" FORCE)
set(BACHI_BUILD_TESTS OFF CACHE BOOL "" FORCE)
add_subdirectory("${BACHI_ENGINE_ABS}" bachi_engine_build)
add_library(bachi_jni SHARED bachi_jni.cpp bachi_transformer.cpp
    "${BACHI_ENGINE_ABS}/src/rnn.cpp"
    "${BACHI_ENGINE_ABS}/src/bpe.cpp"
    "${BACHI_ENGINE_ABS}/src/tokenizer.cpp"
    "${BACHI_ENGINE_ABS}/src/optimizer.cpp"
    "${BACHI_ENGINE_ABS}/src/tensor.cpp"
)
target_include_directories(bachi_jni PRIVATE "${BACHI_ENGINE_ABS}/include")
target_link_libraries(bachi_jni PRIVATE bachi_engine log)
target_compile_options(bachi_jni PRIVATE -Wall -Wextra -Wpedantic -Werror)
target_link_options(bachi_jni PRIVATE -Wl,-z,max-page-size=16384 -Wl,-z,common-page-size=16384)
