# ==========================================
# 1. miniaudio (Biblioteca estática)
# ==========================================
add_library(miniaudio STATIC
    miniaudio/miniaudio_libvorbis.c
    miniaudio/miniaudio_impl.cpp
)
find_package(Ogg CONFIG REQUIRED)
find_package(Vorbis CONFIG REQUIRED)
target_link_libraries(miniaudio PUBLIC
    Ogg::ogg
    Vorbis::vorbis
    Vorbis::vorbisfile
)

target_include_directories(miniaudio PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/miniaudio>
    $<INSTALL_INTERFACE:include>
)

# ==========================================
# 2. stb (Biblioteca estática com implementação única)
# ==========================================
add_library(stb STATIC
    stb/stb_impl.cpp
)

target_include_directories(stb PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/stb>
    $<INSTALL_INTERFACE:include>
)

# ==========================================
# 3. Silenciar warnings de código de terceiros
# ==========================================
foreach(target miniaudio stb)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W0)
    else()
        target_compile_options(${target} PRIVATE -w)
    endif()
endforeach()

# ==========================================
# 4. Exportação de alvos (para xnppTargets)
# ==========================================
install(TARGETS miniaudio stb
    EXPORT xnppTargets
    ARCHIVE DESTINATION lib
    LIBRARY DESTINATION lib
    RUNTIME DESTINATION bin
)