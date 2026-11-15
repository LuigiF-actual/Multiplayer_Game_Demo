

add_executable("client_demo" "main.cpp")

include(Dependencies.cmake)

target_link_libraries(client_demo 
    PRIVATE
    ws2_32
    mswsock
    raylib
)



find_program(CLANG_TIDY_EXE NAMES clang-tidy)

if(CLANG_TIDY_EXE)
    set_target_properties(client_demo PROPERTIES
        CXX_CLANG_TIDY "${CLANG_TIDY_EXE}"
    )
endif()