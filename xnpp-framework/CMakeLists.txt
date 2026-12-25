# Includes directory
set(PROJECT_INCLUDES_DIR "${CMAKE_CURRENT_SOURCE_DIR}/include")

set(XNPP_FRAMEWORK_SRC        
    "sources/Game/GraphicsDeviceManager.cpp"    
    "sources/Game/Game.cpp"    
    "sources/Graphics/Graphics.cpp"
    "sources/Input/Input.cpp"
    "sources/App.cpp"
    "sources/IO.cpp"
    "sources/Type.cpp"
    "sources/TitleContainer.cpp"
    "sources/Log.cpp" 
    "sources/Content.cpp"
    "sources/Media/Media.cpp"
    "sources/Audio/Audio.cpp"     
)

set(XNPP_PLATFORM_SRC
    "sources/Game/SdlGame.cpp"
    "sources/Input/SdlInput.cpp" 
    "sources/Graphics/BgfxGraphics.cpp"
    "sources/MaAudioEngine.cpp" 
    "sources/Audio/MaAudio.cpp" 
    "sources/Media/MaMedia.cpp"
)

add_library(xnpp
        ${XNPP_FRAMEWORK_SRC}
        ${XNPP_PLATFORM_SRC}
)

# Export/import logic:
if(BUILD_SHARED_LIBS)
    # If it’s a DLL, we tell only xnpp to export the symbols.
    # Consumers do not receive this macro and fall back to 'dllimport'.
    target_compile_definitions(xnpp PRIVATE XNPP_EXPORT_DLL)
    message(STATUS "xnpp: building as SHARED library (XNPP_EXPORT_DLL)")
else()
    # If it is STATIC, we disable import/export.
    # We use PUBLIC so that any target that links to xnpp can be included.
    target_compile_definitions(xnpp PUBLIC XNPP_STATIC)
    message(STATUS "xnpp: building as STATIC library (XNPP_STATIC)")
endif()

target_compile_features(xnpp PUBLIC cxx_std_20)

find_package(SDL3 CONFIG REQUIRED)
find_package(bgfx CONFIG REQUIRED)
find_package(spdlog CONFIG REQUIRED)

target_link_libraries(xnpp   
    PRIVATE 
        spdlog::spdlog
        SDL3::SDL3        
        bgfx::bgfx
        bgfx::bx
        bgfx::bimg
        # -- /third-party
        miniaudio
        stb
)

target_include_directories(xnpp
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>            
)

set_target_properties(xnpp PROPERTIES
    EXPORT_NAME xnpp
)

include(GNUInstallDirs)

install(
    TARGETS xnpp
    EXPORT xnppTargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

install(
    DIRECTORY include/
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

install(
    EXPORT xnppTargets
    FILE xnppTargets.cmake
    NAMESPACE xnpp::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/xnpp
)

include(CMakePackageConfigHelpers)

write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/xnppConfigVersion.cmake"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)

configure_package_config_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/xnppConfig.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/xnppConfig.cmake"
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/xnpp
)

install(
    FILES
        "${CMAKE_CURRENT_BINARY_DIR}/xnppConfig.cmake"
        "${CMAKE_CURRENT_BINARY_DIR}/xnppConfigVersion.cmake"
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/xnpp
)