set(CMAKE_TLS_VERIFY OFF)
include(FetchContent)

# raylib
set(CMAKE_TLS_VERIFY OFF)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    raylib
    URL https://github.com/raysan5/raylib/archive/refs/tags/6.0.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(raylib)


FetchContent_Declare(
    asio
    URL  "https://sourceforge.net/projects/asio/files/asio/1.38.2%20%28Stable%29/asio-1.38.2.tar.gz"
)
FetchContent_MakeAvailable(asio)

target_include_directories(client_demo PRIVATE "${asio_SOURCE_DIR}/include")

FetchContent_Declare(json URL "https://github.com/nlohmann/json/releases/download/v3.12.0/json.tar.xz")
FetchContent_MakeAvailable(json)


FetchContent_Declare(
    raygui
    GIT_REPOSITORY "https://github.com/raysan5/raygui.git"
    GIT_SHALLOW TRUE 
    SYSTEM
)

FetchContent_MakeAvailable(raygui)


if(WIN32)
    target_link_libraries(client_demo PRIVATE ws2_32 mswsock)
    target_compile_definitions(client_demo PRIVATE NOGDI NOUSER)
endif()