add_library(monza106_motor STATIC motor/Motor.cpp motor/Execucao.cpp)
target_include_directories(monza106_motor PUBLIC motor)
set_target_properties(monza106_motor PROPERTIES POSITION_INDEPENDENT_CODE ON)
if(NOT MSVC)
  # sem fusão de operações: o resultado continua igual ao da página também em ARM
  target_compile_options(monza106_motor PRIVATE -ffp-contract=off)
endif()

add_executable(monza106_render testes/render.cpp)
target_link_libraries(monza106_render PRIVATE monza106_motor)
add_executable(monza106_execucao testes/teste_execucao.cpp)
target_link_libraries(monza106_execucao PRIVATE monza106_motor)
add_test(NAME paridade_106 COMMAND ${NODE} ${CMAKE_CURRENT_SOURCE_DIR}/testes/paridade.mjs $<TARGET_FILE:monza106_render>)
add_test(NAME execucao_106 COMMAND monza106_execucao)

if(NOT MONZA_PLUGIN)
  return()
endif()

# painel: gerado da página web a cada configuração
set(PAINEL ${CMAKE_CURRENT_BINARY_DIR}/painel)
execute_process(COMMAND ${NODE} ${CMAKE_CURRENT_SOURCE_DIR}/gera-painel.mjs ${PAINEL} COMMAND_ERROR_IS_FATAL ANY)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
  ${CMAKE_CURRENT_SOURCE_DIR}/gera-painel.mjs ${CMAKE_CURRENT_SOURCE_DIR}/../comum/ponte.js ${CMAKE_CURRENT_SOURCE_DIR}/../../106-original/index.html)
file(GLOB PAINEL_ARQ ${PAINEL}/*)
juce_add_binary_data(Monza106Painel NAMESPACE Painel SOURCES ${PAINEL_ARQ})
set_target_properties(Monza106Painel PROPERTIES POSITION_INDEPENDENT_CODE ON)

juce_add_plugin(Monza106
  PRODUCT_NAME "Monza 106" COMPANY_NAME "Monza" BUNDLE_ID "com.monza.106"
  PLUGIN_MANUFACTURER_CODE Mnza PLUGIN_CODE M106
  FORMATS VST3 Standalone
  IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE NEEDS_MIDI_OUTPUT FALSE
  VST3_CATEGORIES Instrument Synth
  NEEDS_WEBVIEW2 TRUE NEEDS_WEB_BROWSER TRUE
  COPY_PLUGIN_AFTER_BUILD FALSE)
target_sources(Monza106 PRIVATE plugin/Processador.cpp plugin/Editor.cpp)
target_compile_definitions(Monza106 PUBLIC
  JUCE_WEB_BROWSER=1 JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(Monza106 PRIVATE monza106_motor Monza106Painel juce::juce_audio_utils juce::juce_gui_extra
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
if(MSVC)
  target_compile_options(Monza106 PRIVATE /utf-8)
endif()

juce_add_console_app(monza106_estado)
target_sources(monza106_estado PRIVATE testes/teste_estado.cpp)
target_link_libraries(monza106_estado PRIVATE Monza106)
target_include_directories(monza106_estado PRIVATE plugin $<TARGET_PROPERTY:Monza106,INCLUDE_DIRECTORIES>)
target_compile_definitions(monza106_estado PRIVATE $<TARGET_PROPERTY:Monza106,COMPILE_DEFINITIONS>)
add_test(NAME estado_106 COMMAND monza106_estado)
