cmake_minimum_required(VERSION 3.16)

project(TurboTappin LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(TurboTappin WIN32
    src/main.cpp
    res/TurboTappin.rc
)

if (MSVC)
    target_compile_definitions(TurboTappin PRIVATE
        UNICODE
        _UNICODE
        NOMINMAX
        WIN32_LEAN_AND_MEAN
    )

    target_compile_options(TurboTappin PRIVATE /utf-8)
endif()

target_link_libraries(TurboTappin PRIVATE
    user32
    gdi32
    comdlg32
)
