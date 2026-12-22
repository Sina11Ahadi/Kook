add_library(kookcore STATIC
    src/theory/santur.cpp
    src/theory/scales.cpp
    src/theory/tuning.cpp
    src/theory/note_names.cpp
    src/theory/presets.cpp
    src/theory/gusheh.cpp
    src/dsp/fft.cpp
    src/dsp/mpm.cpp
    src/dsp/yin.cpp
    src/dsp/onset.cpp
    src/dsp/beat_analyzer.cpp
    src/dsp/spectrum.cpp
    src/tuner_engine.cpp
)

target_include_directories(kookcore
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_features(kookcore PUBLIC cxx_std_17)
