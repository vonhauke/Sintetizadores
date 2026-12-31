# Receita comum. ID é o nome da pasta; o plugin traz motor/, plugin/, testes/ e gera-painel.mjs.
set(COMUM ${CMAKE_CURRENT_LIST_DIR})

function(monza_motor ID)                                   # motor em C++ e os testes que não precisam do JUCE
  add_library(monza_${ID}_motor STATIC motor/Motor.cpp)
  target_include_directories(monza_${ID}_motor PUBLIC motor ${COMUM})
  set_target_properties(monza_${ID}_motor PROPERTIES POSITION_INDEPENDENT_CODE ON)
  if(NOT MSVC)
    # sem fusão de operações: o resultado continua igual ao da página também em ARM
    target_compile_options(monza_${ID}_motor PRIVATE -ffp-contract=off)
  else()
    target_compile_options(monza_${ID}_motor PRIVATE /utf-8)
  endif()
  add_executable(monza_${ID}_render testes/render.cpp)
  target_link_libraries(monza_${ID}_render PRIVATE monza_${ID}_motor)
  add_executable(monza_${ID}_teclas testes/teste_teclas.cpp)
  target_link_libraries(monza_${ID}_teclas PRIVATE monza_${ID}_motor)
  add_test(NAME paridade_${ID} COMMAND ${NODE} ${CMAKE_CURRENT_SOURCE_DIR}/testes/paridade.mjs $<TARGET_FILE:monza_${ID}_render>)
  add_test(NAME teclas_${ID} COMMAND monza_${ID}_teclas)
endfunction()

function(monza_plugin ID ALVO NOME CODIGO BUNDLE PAGINA)   # PAGINA: a página web de origem, a partir da raiz do repositório
  # painel: gerado da página web a cada configuração
  set(PAINEL ${CMAKE_CURRENT_BINARY_DIR}/painel)
  execute_process(COMMAND ${NODE} ${CMAKE_CURRENT_SOURCE_DIR}/gera-painel.mjs ${PAINEL} COMMAND_ERROR_IS_FATAL ANY)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/gera-painel.mjs ${COMUM}/painel.mjs ${COMUM}/ponte.js ${COMUM}/../../${PAGINA})
  file(GLOB PAINEL_ARQ ${PAINEL}/*)
  juce_add_binary_data(${ALVO}Painel NAMESPACE Painel SOURCES ${PAINEL_ARQ})
  set_target_properties(${ALVO}Painel PROPERTIES POSITION_INDEPENDENT_CODE ON)

  juce_add_plugin(${ALVO}
    PRODUCT_NAME "${NOME}" COMPANY_NAME "Monza" BUNDLE_ID "${BUNDLE}"
    PLUGIN_MANUFACTURER_CODE Mnza PLUGIN_CODE ${CODIGO}
    FORMATS VST3 Standalone
    IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE NEEDS_MIDI_OUTPUT FALSE
    VST3_CATEGORIES Instrument Synth
    NEEDS_WEBVIEW2 TRUE NEEDS_WEB_BROWSER TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE)
  target_sources(${ALVO} PRIVATE plugin/Processador.cpp ${COMUM}/plugin/Base.cpp ${COMUM}/plugin/Janela.cpp)
  target_include_directories(${ALVO} PUBLIC ${COMUM}/plugin)
  target_compile_definitions(${ALVO} PUBLIC
    JUCE_WEB_BROWSER=1 JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
  target_link_libraries(${ALVO} PRIVATE monza_${ID}_motor ${ALVO}Painel juce::juce_audio_utils juce::juce_gui_extra
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
  if(MSVC)
    target_compile_options(${ALVO} PRIVATE /utf-8)
  endif()

  juce_add_console_app(monza_${ID}_estado)
  target_sources(monza_${ID}_estado PRIVATE testes/teste_estado.cpp)
  target_link_libraries(monza_${ID}_estado PRIVATE ${ALVO})
  target_include_directories(monza_${ID}_estado PRIVATE plugin $<TARGET_PROPERTY:${ALVO},INCLUDE_DIRECTORIES>)
  target_compile_definitions(monza_${ID}_estado PRIVATE $<TARGET_PROPERTY:${ALVO},COMPILE_DEFINITIONS>)
  if(MSVC)
    target_compile_options(monza_${ID}_estado PRIVATE /utf-8)
  endif()
  add_test(NAME estado_${ID} COMMAND monza_${ID}_estado)
endfunction()
