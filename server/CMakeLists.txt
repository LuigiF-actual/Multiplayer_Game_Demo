set(HEADER_FILES
    "Includes/TCPServer.hpp"
    "Includes/ColorDef.hpp"
    "Includes/JsonStructs.hpp"
    "Includes/MessageTypes.hpp"
    "Includes/UDPServer.hpp"
    "Includes/MessageFrame.hpp"
)

set(SOURCES_FILES
    "main.cpp"
)

add_executable(server_demo)

include(Dependencies.cmake)

find_package(Threads REQUIRED)

target_link_libraries(server_demo PRIVATE
    nlohmann_json::nlohmann_json
    Threads::Threads
)

if(WIN32)
    target_link_libraries(server_demo PRIVATE
        ws2_32
        mswsock
    )
endif()

target_sources(server_demo PRIVATE
    ${HEADER_FILES}
    ${SOURCES_FILES}
)

find_program(CLANG_TIDY_EXE NAMES clang-tidy)

if(CLANG_TIDY_EXE)
    if(MSVC)
        set_target_properties(server_demo PROPERTIES
            CXX_CLANG_TIDY "${CLANG_TIDY_EXE};--extra-arg=/EHsc"
        )
    else()
        set_target_properties(server_demo PROPERTIES
            CXX_CLANG_TIDY "${CLANG_TIDY_EXE}"
        )
    endif()
endif()