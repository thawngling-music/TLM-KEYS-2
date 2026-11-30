# TLM Signature Keys — plugin target.
# Audio core: Dexed (GPL-3) sources, unmodified except for the marked TLM
# patches in PluginProcessor.h/.cpp. UI + FX + Layer B: source/tlm (original).

set(TLM_FORMATS Standalone VST3)
if(APPLE)
    list(APPEND TLM_FORMATS AU)
endif()

juce_add_plugin(TlmSignatureKeys
    VERSION "0.1.0"
    COMPANY_NAME "TLM"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    PLUGIN_MANUFACTURER_CODE TLMu
    PLUGIN_CODE Tlmk
    FORMATS ${TLM_FORMATS}
    PRODUCT_NAME "TLM Signature Keys"
    DESCRIPTION "TLM Signature Keys - free R&B FM keys"
    BUNDLE_ID "com.tlm.signaturekeys"
    COPY_PLUGIN_AFTER_BUILD FALSE)

juce_add_binary_data(TlmResources SOURCES ../assets/builtin_pgm.zip tlm/resources/home.jpg tlm/resources/fx.jpg)

juce_generate_juce_header(TlmSignatureKeys)

target_sources(TlmSignatureKeys PRIVATE
    # --- msfa FM engine (Apache-2.0) ---
    msfa/dx7note.cc
    msfa/env.cc
    msfa/exp2.cc
    msfa/fm_core.cc
    msfa/fm_op_kernel.cc
    msfa/freqlut.cc
    msfa/lfo.cc
    msfa/pitchenv.cc
    msfa/sin.cc
    msfa/tuning.cc
    msfa/porta.cpp

    # --- Dexed engine + processor (GPL-3) ---
    engine/EngineMkI.cpp
    engine/EngineOpl.cpp
    PluginProcessor.cpp
    PluginData.cpp
    PluginFx.cpp
    Tuning.cpp
    core/Cartridge.cpp
    core/Program.cpp
    midi/SysexComm.cpp
    midi/PluginMidi.cpp
    parameter/DexedApvts.cpp
    parameter/ParametersMapper.cpp
    parameter/State.cpp
    parameter/Preference.cpp

    # --- MTS-ESP client (MIT) ---
    ${mtsesp_SOURCE_DIR}/Client/libMTSClient.cpp

    # --- TLM original code ---
    tlm/TlmEditor.cpp
)

target_include_directories(TlmSignatureKeys PRIVATE
    .
    ${mtsesp_SOURCE_DIR}/Client
    ${tuninglib_SOURCE_DIR}/include
)

target_compile_features(TlmSignatureKeys PRIVATE cxx_std_20)

target_compile_definitions(TlmSignatureKeys PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_ALSA=0
    JUCE_JACK=0
    JUCE_MODAL_LOOPS_PERMITTED=1
    JUCE_REPORT_APP_USAGE=0
)

target_link_libraries(TlmSignatureKeys PRIVATE
    TlmResources
    juce::juce_audio_basics
    juce::juce_audio_devices
    juce::juce_audio_formats
    juce::juce_audio_plugin_client
    juce::juce_audio_processors
    juce::juce_audio_utils
    juce::juce_core
    juce::juce_data_structures
    juce::juce_events
    juce::juce_graphics
    juce::juce_gui_basics
    juce::juce_gui_extra
)
