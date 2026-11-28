# Candidate Registration Filter (Windows .exe, C++17 core + Win32 GUI)

## Folder structure
CandidateFilter/
  CMakeLists.txt
  vcpkg.json              (miniz + pugixml, used only for .xlsx)
  core/                   pure C++17, no UI
    Types.h  TextUtil.h  TableReader.{h,cpp}  XlsxReader.{h,cpp}  Analyzer.{h,cpp}
  gui/main.cpp            Win32 UI, calls core only
  tests/                  core_test.cpp, xlsx_stub.cpp
  sample_data/            candidates.csv, odisha_colleges.csv

## Build (Visual Studio 2022 "x64 Native Tools Command Prompt")
  git clone https://github.com/microsoft/vcpkg C:\vcpkg
  C:\vcpkg\bootstrap-vcpkg.bat
  set VCPKG_ROOT=C:\vcpkg
  cmake -B build -S . -DCMAKE_TOOLCHAIN_FILE=%VCPKG_ROOT%/scripts/buildsystems/vcpkg.cmake -DVCPKG_TARGET_TRIPLET=x64-windows-static
  cmake --build build --config Release
  -> build\Release\CandidateFilter.exe

## Core test (any OS, no xlsx needed)
  g++ -std=c++17 -Icore core/Analyzer.cpp core/TableReader.cpp tests/xlsx_stub.cpp tests/core_test.cpp -o core_test && ./core_test
