cmake_minimum_required(VERSION 3.22)

# Antes de project(): binario universal (Intel + Apple Silicon) desde Catalina
set(CMAKE_OSX_ARCHITECTURES "x86_64;arm64" CACHE STRING "Arquitecturas macOS")
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.15" CACHE STRING "macOS minimo")

project(hb_plugins VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.13
    GIT_SHALLOW    TRUE)
FetchContent_MakeAvailable(JUCE)

# Fuente del logo: poner el archivo en fonts/logo.ttf (ver README)
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/fonts/logo.ttf")
    juce_add_binary_data(hb_font SOURCES fonts/logo.ttf)
    set_target_properties(hb_font PROPERTIES POSITION_INDEPENDENT_CODE ON)
    set(HB_HAS_LOGO_FONT 1)
else()
    set(HB_HAS_LOGO_FONT 0)
    message(STATUS "Sin fonts/logo.ttf: el logo usa una fuente provisional")
endif()

# hb_plugin(objetivo "Nombre" CODIGO id_de_paquete fuente)
function(hb_plugin target name code bundle source)
    juce_add_plugin(${target}
        COMPANY_NAME "AsthomHB"
        BUNDLE_ID com.asthomhb.${bundle}
        PLUGIN_MANUFACTURER_CODE Asth
        PLUGIN_CODE ${code}
        FORMATS VST3
        PRODUCT_NAME "${name}"
        VST3_CATEGORIES Fx
        COPY_PLUGIN_AFTER_BUILD FALSE)
    target_sources(${target} PRIVATE Source/Editor.cpp ${source})
    target_include_directories(${target} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} Source)
    target_compile_definitions(${target} PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        HB_HAS_LOGO_FONT=${HB_HAS_LOGO_FONT})
    target_link_libraries(${target}
        PRIVATE juce::juce_audio_utils
        PUBLIC juce::juce_recommended_config_flags
               juce::juce_recommended_lto_flags
               juce::juce_recommended_warning_flags)
    if(HB_HAS_LOGO_FONT)
        target_link_libraries(${target} PRIVATE hb_font)
    endif()
endfunction()

hb_plugin(chorus "HB Vintage Chorus" Hbch vintagechorus Source/Chorus.cpp)
hb_plugin(reverb "Niceverb"          Nvrb niceverb      Source/Reverb.cpp)
hb_plugin(delay  "HB Delay"          Hbdl delay         Source/Delay.cpp)

# Prueba sin DAW: procesa audio y guarda una captura de cada pantalla
option(HB_TESTS "Compilar las pruebas" OFF)
if(HB_TESTS)
    foreach(plugin chorus reverb delay)
        juce_add_console_app(${plugin}_test PRODUCT_NAME "${plugin}_test")
        target_sources(${plugin}_test PRIVATE Tests/Check.cpp)
        target_include_directories(${plugin}_test PRIVATE Source
            $<TARGET_PROPERTY:${plugin},INCLUDE_DIRECTORIES>)
        target_compile_definitions(${plugin}_test PRIVATE $<TARGET_PROPERTY:${plugin},COMPILE_DEFINITIONS>)
        target_link_libraries(${plugin}_test PRIVATE ${plugin} juce::juce_audio_utils)
    endforeach()
endif()
