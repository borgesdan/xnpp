# =========================
# Content Pipeline Library
# =========================
add_library(xnpp-content-pipeline
    source/Xna/ContentPipeline/Serialization/Compiler/ContentWriter.cpp
    source/Xna/ContentPipeline/PathUtils.cpp
    source/Xna/ContentPipeline/Serialization/Compiler/ContentCompiler.cpp
    source/Xna/ContentPipeline/BuildCoordinator.cpp
    source/Xna/ContentPipeline/BuildCoordinatorSettings.cpp
    source/Xna/ContentPipeline/BuildItemCollection.cpp
    source/Xna/ContentPipeline/ImporterManager.cpp
    source/Xna/ContentPipeline/OpaqueDataDictionary.cpp
    source/Xna/ContentPipeline/ProcessorManager.cpp
    source/Xna/ContentPipeline/TimestampCache.cpp
    source/Xna/ContentPipeline/XnaContentProcessorContext.cpp
    source/Xna/ContentPipeline/BuildContent.cpp
    source/Xna/ContentPipeline/BuildTask.cpp
    source/Xna/ContentPipeline/App.cpp
    source/Xna/ContentPipeline/ConsoleColor.cpp
    source/Xna/ContentPipeline/BuildRequestProxy.cpp

    # Importers
    source/Xna/ContentPipeline/Importers/TextureImporter.cpp
    source/Xna/ContentPipeline/Importers/FontDescriptionImporter.cpp
    source/Xna/ContentPipeline/Importers/WavImporter.cpp
    source/Xna/ContentPipeline/Importers/WmaImporter.cpp
    source/Xna/ContentPipeline/Importers/OggImporter.cpp
     source/Xna/ContentPipeline/Importers/ModelImporter.cpp

    # Graphics
    source/Xna/ContentPipeline/Graphics/MipmapChainCollection.cpp
    source/Xna/ContentPipeline/Graphics/FontDescription.cpp

    # Processors
    source/Xna/ContentPipeline/Processors/TextureProcessor.cpp
    source/Xna/ContentPipeline/Processors/FontDescriptionProcessor.cpp
    source/Xna/ContentPipeline/Processors/SoundEffectProcessor.cpp
    source/Xna/ContentPipeline/Processors/SongProcessor.cpp
    source/Xna/ContentPipeline/Processors/ModelProcessor.cpp

    # Audio
    source/Xna/ContentPipeline/Audio/AudioFormat.cpp
    source/Xna/ContentPipeline/Audio/AudioHelper.cpp

    # Writers
    source/Xna/ContentPipeline/Serialization/Compiler/SoundEffectWriter.cpp
    source/Xna/ContentPipeline/Serialization/Compiler/SongWriter.cpp
    source/Xna/ContentPipeline/Serialization/Compiler/ContentTypeWriter.cpp
   source/Xna/ContentPipeline/Serialization/Compiler/ModelWriter.cpp    
 )

target_compile_features(xnpp-content-pipeline PRIVATE cxx_std_20)

# =========================
# EXPORT
# =========================

# Lógica mágica de exportação/importação:
if(BUILD_SHARED_LIBS)
    # Se for DLL, dizemos APENAS para o xnpp exportar os símbolos.
    # Os consumidores não recebem essa macro e caem no 'dllimport'.
    target_compile_definitions(xnpp-content-pipeline PRIVATE XNPP_EXPORT_DLL)
else()
    # Se for ESTÁTICO, nós desligamos o import/export.
    # Usamos PUBLIC para que qualquer target que faça link com xnpp 
    # (como seus .exe) também herde a macro XNPP_STATIC automaticamente!
    target_compile_definitions(xnpp-content-pipeline PUBLIC XNPP_STATIC)
endif()

# =========================
# Dependencies
# =========================
find_package(nlohmann_json CONFIG REQUIRED)
find_package(pugixml CONFIG REQUIRED)
find_package(Freetype REQUIRED)
find_package(Freetype REQUIRED)
find_package(assimp CONFIG REQUIRED)

target_include_directories(xnpp-content-pipeline
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_link_libraries(xnpp-content-pipeline
    PUBLIC
        xnpp
    PRIVATE
        miniaudio
        stb
        nlohmann_json::nlohmann_json
        pugixml::pugixml
        Freetype::Freetype
        assimp::assimp
)

# =========================
# Install
# =========================
install(
    TARGETS xnpp-content-pipeline
    EXPORT xnppTargets
    ARCHIVE DESTINATION lib
    LIBRARY DESTINATION lib
    RUNTIME DESTINATION bin
)

install(
    DIRECTORY include/
    DESTINATION include
)