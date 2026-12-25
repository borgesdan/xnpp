# ==========================================
# miniaudio
# ==========================================
add_library(miniaudio STATIC
    "miniaudio/miniaudio_libvorbis.c"
    "miniaudio/miniaudio_impl.cpp"
)

# When updating the vcpkg baseline, CMake has trouble finding OggConfig.cmake and OggTargets.cmake.
set(Ogg_DIR
    "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/share/ogg"
)

find_package(Vorbis CONFIG REQUIRED)
target_link_libraries(miniaudio PUBLIC
    Vorbis::vorbis
    Vorbis::vorbisfile
)

target_include_directories(miniaudio PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/miniaudio>
    $<INSTALL_INTERFACE:include>
)

# ==========================================
# stb
# ==========================================
add_library(stb STATIC
    stb/stb_impl.cpp
)

target_include_directories(stb PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/stb>
    $<INSTALL_INTERFACE:include>
)

# ==========================================
# Silence warnings from third-party code
# ==========================================
foreach(target miniaudio stb)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W0)
    else()
        target_compile_options(${target} PRIVATE -w)
    endif()
endforeach()

# ==========================================
# Targets
# ==========================================
install(TARGETS miniaudio stb
    EXPORT xnppTargets
    ARCHIVE DESTINATION lib
    LIBRARY DESTINATION lib
    RUNTIME DESTINATION bin
)