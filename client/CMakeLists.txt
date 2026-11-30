set(HEADER_FILES
    "Includes/Player.hpp"
    "Includes/PlayerInformation.hpp"
    "Includes/TCPConnetion.hpp"
    "Includes/UDPConnection.hpp"
    "Includes/ClientSettings.hpp"
    "Includes/IPaddress.hpp"
    "Includes/MessageTypes.hpp"
    "Includes/JsonStructs.hpp"
    "Includes/MessageFrame.hpp"
)

add_executable(client_demo)

include(Dependencies.cmake)

find_package(Threads REQUIRED)

target_include_directories(client_demo PRIVATE
    "${raygui_SOURCE_DIR}/src"
)

target_link_libraries(client_demo PRIVATE
    raylib
    nlohmann_json::nlohmann_json
    Threads::Threads
)

if(WIN32)
    target_link_libraries(client_demo PRIVATE
        ws2_32
        mswsock
    )
endif()

target_sources(client_demo PRIVATE
    ${HEADER_FILES}
    main.cpp
)

find_program(CLANG_TIDY_EXE NAMES clang-tidy)

if(CLANG_TIDY_EXE)
    if(MSVC)
        set_target_properties(client_demo PROPERTIES
            CXX_CLANG_TIDY "${CLANG_TIDY_EXE};--extra-arg=/EHsc"
        )
    else()
        set_target_properties(client_demo PROPERTIES
            CXX_CLANG_TIDY "${CLANG_TIDY_EXE}"
        )
    endif()
endif()