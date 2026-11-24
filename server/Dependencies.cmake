include(FetchContent)

FetchContent_Declare(
    asio
    URL "https://sourceforge.net/projects/asio/files/asio/1.38.2%20%28Stable%29/asio-1.38.2.tar.gz"
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(asio)

target_include_directories(server_demo PRIVATE
    "${asio_SOURCE_DIR}/include"
)

FetchContent_Declare(
    json
    URL "https://github.com/nlohmann/json/releases/download/v3.12.0/json.tar.xz"
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(json)