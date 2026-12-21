cmake_minimum_required(VERSION 3.20)
project(ParallelTextSearch LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

option(PTS_NATIVE "Tối ưu cho CPU đang build (-march=native)" ON)

find_package(OpenMP REQUIRED)

# MinGW: chép DLL runtime (libgomp, libstdc++, libgcc, winpthread) của ĐÚNG compiler đang
# dùng vào cạnh các .exe. Windows tìm DLL trong thư mục của .exe trước PATH, nên chương
# trình không nạp nhầm DLL của bộ GCC khác trong PATH (Git, Strawberry Perl, MSYS...).
# Trộn DLL của hai bộ GCC (msvcrt vs ucrt) gây crash 0xc0000374 (heap corruption).
# (Không liên kết -static được: libgomp.a của một số bản MinGW cần dlopen/libdl.)
if(MINGW)
    get_filename_component(PTS_CXX_BIN "${CMAKE_CXX_COMPILER}" DIRECTORY)
    foreach(dll libgomp-1.dll libstdc++-6.dll libgcc_s_seh-1.dll libwinpthread-1.dll libdl.dll)
        if(EXISTS "${PTS_CXX_BIN}/${dll}")
            file(COPY "${PTS_CXX_BIN}/${dll}" DESTINATION "${CMAKE_BINARY_DIR}")
        endif()
    endforeach()
endif()

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra)
    if(PTS_NATIVE)
        add_compile_options(-march=native)
    endif()
endif()

# ---------------------------------------------------------------------------
# Chọn mã thật hoặc mã tạm (stub).
# Khi TV1/TV2 thêm src/search/<Unit>.cpp hoặc src/vector/<Unit>.cpp, CMake tự
# dùng file thật (cần chạy lại bước configure: scripts/build.ps1 làm việc này).
# Stub chỉ để TV3 phát triển benchmark/test trước; KHÔNG dùng số liệu của stub.
# ---------------------------------------------------------------------------
set(PTS_CORE_SOURCES
    src/io/FileReader.cpp
    src/utils/NaiveSearch.cpp
    src/benchmark/Benchmark.cpp
)
set(PTS_STUB_DEFINES "")
set(PTS_STUB_LIST "")

foreach(pair
        "search;KMPSequential" "search;KMPParallel" "search;KMPStreaming"
        "vector;DotProductSequential" "vector;DotProductParallel")
    list(GET pair 0 dir)
    list(GET pair 1 unit)
    if(EXISTS "${CMAKE_SOURCE_DIR}/src/${dir}/${unit}.cpp")
        list(APPEND PTS_CORE_SOURCES "src/${dir}/${unit}.cpp")
    else()
        list(APPEND PTS_CORE_SOURCES "src/stubs/${unit}Stub.cpp")
        string(TOUPPER "${unit}" unit_upper)
        list(APPEND PTS_STUB_DEFINES "PTS_STUB_${unit_upper}=1")
        list(APPEND PTS_STUB_LIST "${unit}")
    endif()
endforeach()

if(PTS_STUB_LIST)
    message(WARNING "Đang dùng STUB cho: ${PTS_STUB_LIST}. Kết quả đo của stub không phải số liệu thực nghiệm.")
endif()

add_library(pts_core STATIC ${PTS_CORE_SOURCES})
target_include_directories(pts_core PUBLIC include)
target_link_libraries(pts_core PUBLIC OpenMP::OpenMP_CXX)
if(WIN32)
    target_link_libraries(pts_core PUBLIC psapi)
endif()

string(TOUPPER "${CMAKE_BUILD_TYPE}" build_type_upper)
target_compile_definitions(pts_core PUBLIC
    ${PTS_STUB_DEFINES}
    PTS_DATA_DIR="${CMAKE_SOURCE_DIR}/data"
    PTS_BUILD_TYPE="${CMAKE_BUILD_TYPE}"
    PTS_CXX_FLAGS="${CMAKE_CXX_FLAGS} ${CMAKE_CXX_FLAGS_${build_type_upper}} -march=native:${PTS_NATIVE} OpenMP:${OpenMP_CXX_VERSION}"
)

# ---------------------------------------------------------------------------
# Chương trình
# ---------------------------------------------------------------------------
add_executable(pts_search src/main.cpp)
target_link_libraries(pts_search PRIVATE pts_core)

add_executable(pts_bench src/benchmark/BenchMain.cpp)
target_link_libraries(pts_bench PRIVATE pts_core)

add_executable(pts_bench_dot src/benchmark/BenchDotMain.cpp)
target_link_libraries(pts_bench_dot PRIVATE pts_core)

add_executable(pts_datagen src/utils/DataGenerator.cpp)
target_link_libraries(pts_datagen PRIVATE pts_core)

# ---------------------------------------------------------------------------
# Kiểm thử
# ---------------------------------------------------------------------------
enable_testing()
foreach(test_name test_file_reader test_search_correctness test_dot_product test_race_condition)
    add_executable(${test_name} tests/${test_name}.cpp)
    target_link_libraries(${test_name} PRIVATE pts_core)
    add_test(NAME ${test_name} COMMAND ${test_name})
endforeach()
