

set(CMAKE_TLS_VERIFY OFF)
include(FetchContent)

FetchContent_Declare(
    asio
    URL  "https://sourceforge.net/projects/asio/files/asio/1.38.2%20%28Stable%29/asio-1.38.2.tar.gz"
)
FetchContent_MakeAvailable(asio)

target_include_directories(server_demo PRIVATE "${asio_SOURCE_DIR}/include")

FetchContent_Declare(json URL "https://github.com/nlohmann/json/releases/download/v3.12.0/json.tar.xz")
FetchContent_MakeAvailable(json)

if(WIN32)
    target_link_libraries(server_demo PRIVATE ws2_32 mswsock)
    target_compile_definitions(server_demo PRIVATE NOGDI NOUSER)
endif()