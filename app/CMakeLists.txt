qt_standard_project_setup()

qt_add_executable(kook
    main.cpp
    AppSettings.h
    AppSettings.cpp
    LanguageManager.h
    LanguageManager.cpp
    AudioInput.h
    AudioInput.cpp
    ToneGenerator.h
    ToneGenerator.cpp
    SanturModel.h
    SanturModel.cpp
    SpectrumItem.h
    SpectrumItem.cpp
    TunerController.h
    TunerController.cpp
)

qt_add_qml_module(kook
    URI Kook
    VERSION 1.0
    RESOURCE_PREFIX "/qt/qml"
    QML_FILES
        qml/Main.qml
        qml/AccidentalIcon.qml
        qml/NoteLabel.qml
        qml/TunerGauge.qml
        qml/SanturMap.qml
        qml/PresetPicker.qml
        qml/GuidedPanel.qml
        qml/RetunePanel.qml
        qml/SpectrumView.qml
        qml/SettingsDialog.qml
    RESOURCES
        assets/icon/kook.svg
        assets/accidentals/flat.svg
        assets/accidentals/koron.svg
        assets/accidentals/natural.svg
        assets/accidentals/sori.svg
        assets/accidentals/sharp.svg
        assets/fonts/Vazirmatn-Regular.ttf
        assets/fonts/Vazirmatn-SemiBold.ttf
)

qt_add_translations(kook
    TS_FILES
        i18n/kook_fa.ts
        i18n/kook_en.ts
)

target_link_libraries(kook PRIVATE
    kookcore
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::Multimedia
)

if(TARGET Qt6::Svg)
    target_link_libraries(kook PRIVATE Qt6::Svg)
endif()

if(ANDROID)
    math(EXPR _kook_android_ver_code
        "${PROJECT_VERSION_MAJOR} * 10000 + ${PROJECT_VERSION_MINOR} * 100 + ${PROJECT_VERSION_PATCH}")
    if(_kook_android_ver_code LESS 106)
        set(_kook_android_ver_code 106)
    endif()
    set_target_properties(kook PROPERTIES
        QT_ANDROID_PACKAGE_NAME "io.github.sina11ahadi.kook"
        QT_ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_SOURCE_DIR}/packaging/android"
        QT_ANDROID_TARGET_SDK_VERSION 34
        QT_ANDROID_MIN_SDK_VERSION 26
        QT_ANDROID_VERSION_NAME "${PROJECT_VERSION}"
        QT_ANDROID_VERSION_CODE ${_kook_android_ver_code}
    )
endif()

if(UNIX AND NOT ANDROID AND NOT APPLE)
    include(GNUInstallDirs)
    install(TARGETS kook
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
        BUNDLE DESTINATION ${CMAKE_INSTALL_BINDIR}
    )
    install(FILES ${CMAKE_SOURCE_DIR}/packaging/linux/kook.desktop
        DESTINATION ${CMAKE_INSTALL_DATADIR}/applications
    )
    install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/assets/icon/kook.svg
        DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps
    )
endif()
