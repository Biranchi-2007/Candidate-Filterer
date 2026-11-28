cmake_minimum_required(VERSION 3.21)
project(CandidateFilter LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)          # change to 20 if you like
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Static CRT -> single self-contained .exe
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

find_package(miniz CONFIG REQUIRED)
find_package(pugixml CONFIG REQUIRED)

# ---- Core: pure C++, no UI, no Win32 ----
add_library(cf_core STATIC
    core/TextUtil.h core/Types.h
    core/TableReader.h core/TableReader.cpp
    core/XlsxReader.h  core/XlsxReader.cpp
    core/Analyzer.h    core/Analyzer.cpp)
target_include_directories(cf_core PUBLIC core)
target_link_libraries(cf_core PUBLIC miniz::miniz pugixml::pugixml)

# ---- GUI: Win32 only, calls core ----
add_executable(CandidateFilter WIN32 gui/main.cpp)
target_compile_definitions(CandidateFilter PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
target_link_libraries(CandidateFilter PRIVATE cf_core comctl32)
if(MSVC)
  target_compile_options(CandidateFilter PRIVATE /utf-8 /W4)
  target_compile_options(cf_core PRIVATE /utf-8 /W4)
endif()
