cmake_minimum_required(VERSION 3.21)

project(
    NppTabLock
    VERSION 1.0
    DESCRIPTION "Lock Notepad++ to the current document while preserving safe typing"
    LANGUAGES CXX RC)

include(CTest)

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "TabLock currently supports Windows x64 only")
endif()

set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

add_library(TabLock SHARED
    src/Config.cpp
    src/GuardWindow.cpp
    src/KeyboardGuard.cpp
    src/LockModeController.cpp
    src/Logging.cpp
    src/MouseFocusGuard.cpp
    src/NppCommandGuard.cpp
    src/PluginMain.cpp
    src/UiState.cpp
    src/TabLock.rc)

target_include_directories(TabLock PRIVATE include src)
target_compile_features(TabLock PRIVATE cxx_std_17)
target_compile_definitions(TabLock PRIVATE
    UNICODE
    _UNICODE
    WIN32_LEAN_AND_MEAN
    NOMINMAX
    _WIN32_WINNT=0x0601
    WINVER=0x0601)
target_link_libraries(TabLock PRIVATE comctl32 shell32 user32 kernel32)

set_target_properties(TabLock PROPERTIES
    CXX_EXTENSIONS OFF
    PREFIX ""
    OUTPUT_NAME "TabLock")

if(MSVC)
    target_compile_options(TabLock PRIVATE /W4 /WX /permissive- /sdl /guard:cf /utf-8)
    target_link_options(TabLock PRIVATE
        /guard:cf /DYNAMICBASE /NXCOMPAT /HIGHENTROPYVA /CETCOMPAT
        $<$<CONFIG:Release>:/DEBUG:FULL>
        $<$<CONFIG:Release>:/PDBALTPATH:%_PDB%>)
else()
    target_compile_options(TabLock PRIVATE
        -Wall -Wextra -Wpedantic -Werror -fstack-protector-strong)
    target_link_options(TabLock PRIVATE
        -static-libgcc
        -static-libstdc++
        -Wl,--dynamicbase
        -Wl,--nxcompat
        -Wl,--high-entropy-va)
endif()

if(BUILD_TESTING)
    add_executable(TabLockPolicyTests tests/PolicyTests.cpp)
    target_include_directories(TabLockPolicyTests PRIVATE src)
    target_compile_features(TabLockPolicyTests PRIVATE cxx_std_17)
    target_compile_definitions(TabLockPolicyTests PRIVATE
        UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
    set_target_properties(TabLockPolicyTests PROPERTIES CXX_EXTENSIONS OFF)
    if(MSVC)
        target_compile_options(TabLockPolicyTests PRIVATE /W4 /WX /permissive- /sdl /guard:cf /utf-8)
        target_link_options(TabLockPolicyTests PRIVATE
            /guard:cf /DYNAMICBASE /NXCOMPAT /HIGHENTROPYVA /CETCOMPAT)
    else()
        target_compile_options(TabLockPolicyTests PRIVATE
            -Wall -Wextra -Wpedantic -Werror -fstack-protector-strong)
        target_link_options(TabLockPolicyTests PRIVATE -municode -static-libgcc -static-libstdc++)
    endif()
    add_test(NAME TabLock.Policy COMMAND TabLockPolicyTests)
endif()

install(TARGETS TabLock RUNTIME DESTINATION .)

set(CPACK_GENERATOR ZIP)
set(CPACK_PACKAGE_NAME NppTabLock)
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_FILE_NAME "NppTabLock-${PROJECT_VERSION}-x64")
set(CPACK_INCLUDE_TOPLEVEL_DIRECTORY OFF)
include(CPack)
