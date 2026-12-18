cmake_minimum_required(VERSION 3.10.0)
project(your-room-desktop-utils VERSION 0.1.0 LANGUAGES C CXX)


file(GLOB_RECURSE PROJECT_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
)

add_executable(your-room-desktop-utils ${PROJECT_SOURCES}
    include/resource.h
    app.rc)

target_include_directories(your-room-desktop-utils PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/third_party/parsec-vdd/core"
)

target_compile_definitions(your-room-desktop-utils PRIVATE
    UNICODE
    _UNICODE
)

target_link_libraries(your-room-desktop-utils PRIVATE
    setupapi
    cfgmgr32
    shell32
)

