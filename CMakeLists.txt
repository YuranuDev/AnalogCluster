cmake_minimum_required(VERSION 3.21)

project(AnalogCluster VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Gui Network Qml Quick QuickControls2)

qt_standard_project_setup(REQUIRES 6.5)

qt_add_executable(appAnalogCluster
    src/main.cpp
)

set(QML_SOURCES
    qml/Main.qml
    qml/Style.qml
    qml/Gauge.qml
    qml/SubGauge.qml
    qml/Tachometer.qml
    qml/Speedometer.qml
    qml/CenterPanel.qml
    qml/GearIndicator.qml
    qml/MessageCenter.qml
    qml/DigitalReadout.qml
    qml/Telltale.qml
    qml/StartupLogo.qml
    qml/OverlayPanel.qml
    qml/DiagnosticsOverlay.qml
    qml/WarningHistoryOverlay.qml
    qml/SettingsOverlay.qml
    qml/HelpBar.qml
    qml/Icons.qml
    qml/TelltaleIcon.qml
    qml/TurnIndicators.qml
)

# QML ファイルをモジュール直下 (qmldir と同じ階層) に配置する。
# サブディレクトリのままだと暗黙のディレクトリ import とシングルトン解決が競合するため。
foreach(qml_file IN LISTS QML_SOURCES)
    get_filename_component(qml_name "${qml_file}" NAME)
    set_source_files_properties("${qml_file}" PROPERTIES QT_RESOURCE_ALIAS "${qml_name}")
endforeach()
set_source_files_properties(qml/Style.qml qml/Icons.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(appAnalogCluster
    URI AnalogCluster
    VERSION 1.0
    QML_FILES ${QML_SOURCES}
    SOURCES
        # core: 車両データモデル
        src/core/Clock.h src/core/Clock.cpp
        src/core/SignalId.h
        src/core/VehicleSignal.h src/core/VehicleSignal.cpp
        src/core/VehicleData.h src/core/VehicleData.cpp
        # backend: 通信モジュール (UI から独立)
        src/backend/VehicleDataSource.h
        src/backend/SimulationDataSource.h src/backend/SimulationDataSource.cpp
        src/backend/NetworkDataSource.h src/backend/NetworkDataSource.cpp
        src/backend/AcUdpDataSource.h src/backend/AcUdpDataSource.cpp
        # render: InstrumentRenderer
        src/render/GaugeMath.h
        src/render/GaugeSpec.h src/render/GaugeSpec.cpp
        src/render/GaugeLayerItem.h src/render/GaugeLayerItem.cpp
        src/render/DialRenderer.h src/render/DialRenderer.cpp
        src/render/ScaleRenderer.h src/render/ScaleRenderer.cpp
        src/render/NeedleRenderer.h src/render/NeedleRenderer.cpp
        src/render/IlluminationRenderer.h src/render/IlluminationRenderer.cpp
        src/render/WarningRenderer.h src/render/WarningRenderer.cpp
        src/render/ArcFillRenderer.h src/render/ArcFillRenderer.cpp
        # features: DigitalFeatures
        src/features/PeakHold.h src/features/PeakHold.cpp
        src/features/WarningMemory.h src/features/WarningMemory.cpp
        src/features/AdaptiveWarning.h src/features/AdaptiveWarning.cpp
        src/features/ShiftAssist.h src/features/ShiftAssist.cpp
        src/features/SensorDiagnostics.h src/features/SensorDiagnostics.cpp
        # display: DisplayController
        src/display/DayNightController.h src/display/DayNightController.cpp
        src/display/BrightnessController.h src/display/BrightnessController.cpp
        src/display/StartupAnimationController.h src/display/StartupAnimationController.cpp
        # app
        src/app/ClusterApp.h src/app/ClusterApp.cpp
        src/app/PlatformSelector.h src/app/PlatformSelector.cpp
)

target_include_directories(appAnalogCluster PRIVATE
    src
    src/core
    src/backend
    src/render
    src/features
    src/display
    src/app
)

target_compile_definitions(appAnalogCluster PRIVATE
    APP_VERSION="${PROJECT_VERSION}"
)

if(MSVC)
    target_compile_options(appAnalogCluster PRIVATE /W4 /utf-8 /permissive-)
else()
    target_compile_options(appAnalogCluster PRIVATE -Wall -Wextra -Wno-unused-parameter)
endif()

target_link_libraries(appAnalogCluster PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Network
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
)

set_target_properties(appAnalogCluster PROPERTIES
    OUTPUT_NAME analog-cluster
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE TRUE
)

include(GNUInstallDirs)
install(TARGETS appAnalogCluster
    BUNDLE DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
