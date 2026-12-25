# Includes directory
set(PROJECT_INCLUDES_DIR "${CMAKE_CURRENT_SOURCE_DIR}/include")

# Add source to this project's executable.
add_executable(GameTest Game.cpp)

target_compile_features(GameTest PUBLIC cxx_std_20)

#Add tests and install targets

target_link_libraries(GameTest
        PUBLIC
        xnpp
)

target_include_directories(GameTest
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

add_custom_command(TARGET GameTest POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        $<TARGET_FILE:xnpp>
        $<TARGET_FILE_DIR:GameTest>
)

# Configuration to hide the console in Release mode on Windows
if(WIN32)
    target_link_options(GameTest PRIVATE
        $<$<AND:$<CXX_COMPILER_ID:MSVC>,$<NOT:$<CONFIG:Debug>>>:/SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup>
        $<$<AND:$<NOT:$<CXX_COMPILER_ID:MSVC>>,$<NOT:$<CONFIG:Debug>>>:-mwindows>
    )
endif()