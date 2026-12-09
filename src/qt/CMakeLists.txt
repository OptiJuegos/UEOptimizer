cmake_minimum_required(VERSION 3.16)
project(UEOptimizerQt LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTORCC ON)
option(UEOPT_QT_STATIC "Link Qt statically, using the separate static Qt5 SDK" OFF)
if(UEOPT_QT_STATIC)
  # Static Qt plugin import sources live deep inside the SDK. Keep enough
  # path headroom for MinGW's .obj.d dependency files on Win32.
  set(CMAKE_OBJECT_PATH_MAX 220)
endif()
if(MINGW)
  # Use the requested optimization level instead of CMake's default -O3.
  set(CMAKE_CXX_FLAGS_RELEASE "-O2 -DNDEBUG" CACHE STRING
    "Release compiler flags for OptiUE (MinGW)" FORCE)
endif()
option(UEOPT_QT_PREVIEW_NEWER "Allow newer Qt only for a development preview" OFF)
find_package(Qt5 5.6.3 REQUIRED COMPONENTS Widgets Concurrent)
if(NOT UEOPT_QT_PREVIEW_NEWER AND NOT Qt5Core_VERSION_STRING VERSION_EQUAL "5.6.3")
  message(FATAL_ERROR "The Windows XP target requires Qt 5.6.3; detected Qt ${Qt5Core_VERSION_STRING}. Use UEOPT_QT_PREVIEW_NEWER=ON for a development preview.")
endif()

set(UEOPT_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../..")
set(UEOPT_QT_CORE_SOURCES
  ${UEOPT_ROOT}/src/common/FlatJson.cpp
  ${UEOPT_ROOT}/src/engine/EngineDetector.cpp
  ${UEOPT_ROOT}/src/engine/EngineDetectionRules.cpp
  ${UEOPT_ROOT}/src/engine/EnginePeScanner.cpp
  ${UEOPT_ROOT}/src/engine/EngineInstallScanner.cpp
  ${UEOPT_ROOT}/src/engine/VideoMemory.cpp
  ${UEOPT_ROOT}/src/game/GameLibrary.cpp
  ${UEOPT_ROOT}/src/game/GameScanner.cpp
  ${UEOPT_ROOT}/src/game/GameConfigDiscovery.cpp
  ${UEOPT_ROOT}/src/game/ue3/UE3ConfigDiscovery.cpp
  ${UEOPT_ROOT}/src/game/modern/ModernConfigDiscovery.cpp
  ${UEOPT_ROOT}/src/settings/OptimizerSettings.cpp
  ${UEOPT_ROOT}/src/settings/OptimizerPreset.cpp
  ${UEOPT_ROOT}/src/settings/AdvancedTweaksValidation.cpp
  ${UEOPT_ROOT}/src/settings/AdvancedTweakReader.cpp
  ${UEOPT_ROOT}/src/settings/EngineIniWriter.cpp
  ${UEOPT_ROOT}/src/settings/IniDocument.cpp
  ${UEOPT_ROOT}/src/settings/IniDiagnostics.cpp
  ${UEOPT_ROOT}/src/settings/modern/GraphicsEffects.cpp
  ${UEOPT_ROOT}/src/settings/DisplaySettings.cpp
  ${UEOPT_ROOT}/src/settings/DisplayIniStorage.cpp
  ${UEOPT_ROOT}/src/settings/DisplayIniDocument.cpp
  ${UEOPT_ROOT}/src/settings/ue3/UE3Settings.cpp
  ${UEOPT_ROOT}/src/settings/ue3/UE3SettingsTransform.cpp
  ${UEOPT_ROOT}/src/settings/ue3/UE3IniDocument.cpp
  ${UEOPT_ROOT}/src/settings/ue3/UE3PresetControls.cpp
  ${UEOPT_ROOT}/src/input/SliderInput.cpp
  ${UEOPT_ROOT}/src/ui/ue3/UE3SliderViewModel.cpp
  ${UEOPT_ROOT}/src/ui/SettingsActions.cpp
  ${UEOPT_ROOT}/src/settings/storage/AtomicFile.cpp
  ${UEOPT_ROOT}/src/settings/storage/EngineIniStorage.cpp
  ${UEOPT_ROOT}/src/ui/TextCatalog.cpp)
add_library(UEOptimizerQtCore STATIC ${UEOPT_QT_CORE_SOURCES})
target_include_directories(UEOptimizerQtCore PUBLIC "${UEOPT_ROOT}/src")
target_link_libraries(UEOptimizerQtCore PUBLIC shell32 ole32 gdiplus)

add_executable(UEOptimizerGameConfigDiscoveryTest
  "${UEOPT_ROOT}/tests/game_scanner_discovery_test.cpp")
target_link_libraries(UEOptimizerGameConfigDiscoveryTest PRIVATE UEOptimizerQtCore)
add_executable(UEOptimizerUE3SettingsTest
  "${UEOPT_ROOT}/tests/ue3_test.cpp")
target_link_libraries(UEOptimizerUE3SettingsTest PRIVATE UEOptimizerQtCore)
add_executable(UEOptimizerSliderInputTest
  "${UEOPT_ROOT}/tests/slider_input_test.cpp")
target_link_libraries(UEOptimizerSliderInputTest PRIVATE UEOptimizerQtCore)
add_executable(UEOptimizerUE3SliderViewModelTest
  "${UEOPT_ROOT}/tests/ue3_slider_view_model_test.cpp")
target_link_libraries(UEOptimizerUE3SliderViewModelTest PRIVATE UEOptimizerQtCore)
add_executable(UEOptimizerQtSliderSmoke tests/QtJumpSliderSmoke.cpp)
target_link_libraries(UEOptimizerQtSliderSmoke PRIVATE Qt5::Widgets)

add_executable(UEOptimizerQt WIN32 QtMain.cpp QtMainWindow.cpp embedded.qrc
  QtGraphicsPanel.cpp QtAdvancedPanel.cpp QtModernPage.cpp
  QtUE3Page.cpp QtProfileButton.cpp QtSwitch.cpp)
set_target_properties(UEOptimizerQt PROPERTIES OUTPUT_NAME "OptiUE")
if(WIN32)
  enable_language(RC)
  file(TO_CMAKE_PATH "${UEOPT_ROOT}/optiue.ico" UEOPT_ICON_ICO)
  configure_file("${CMAKE_CURRENT_SOURCE_DIR}/optiue.rc.in"
    "${CMAKE_CURRENT_BINARY_DIR}/optiue.rc" @ONLY)
  target_sources(UEOptimizerQt PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/optiue.rc")
endif()
target_link_libraries(UEOptimizerQt PRIVATE UEOptimizerQtCore Qt5::Widgets Qt5::Concurrent)
add_executable(UEOptimizerQtSmoke tests/QtGraphicsPanelSmoke.cpp embedded.qrc
  QtGraphicsPanel.cpp QtSwitch.cpp)
target_link_libraries(UEOptimizerQtSmoke PRIVATE UEOptimizerQtCore Qt5::Widgets)
add_executable(UEOptimizerQtFullUiSmoke tests/QtFullUiSmoke.cpp embedded.qrc
  QtModernPage.cpp QtAdvancedPanel.cpp QtGraphicsPanel.cpp
  QtUE3Page.cpp QtProfileButton.cpp QtSwitch.cpp)
target_link_libraries(UEOptimizerQtFullUiSmoke PRIVATE UEOptimizerQtCore Qt5::Widgets)
add_executable(UEOptimizerQtNavigationSmoke tests/QtNavigationSmoke.cpp embedded.qrc
  QtMainWindow.cpp QtModernPage.cpp QtAdvancedPanel.cpp QtGraphicsPanel.cpp
  QtUE3Page.cpp QtProfileButton.cpp QtSwitch.cpp)
target_link_libraries(UEOptimizerQtNavigationSmoke PRIVATE
  UEOptimizerQtCore Qt5::Widgets Qt5::Concurrent)
if(MINGW)
  # Link MinGW runtimes statically. Qt is static only with UEOPT_QT_STATIC.
  foreach(ueopt_target IN ITEMS
      UEOptimizerGameConfigDiscoveryTest
      UEOptimizerUE3SettingsTest UEOptimizerSliderInputTest
      UEOptimizerUE3SliderViewModelTest
      UEOptimizerQtSliderSmoke
      UEOptimizerQt UEOptimizerQtSmoke UEOptimizerQtFullUiSmoke
      UEOptimizerQtNavigationSmoke)
    target_link_options(${ueopt_target} PRIVATE
      -static -static-libgcc -static-libstdc++)
  endforeach()
endif()

if(UEOPT_QT_STATIC)
  get_target_property(UEOPT_QT_CORE_TYPE Qt5::Core TYPE)
  if(NOT UEOPT_QT_CORE_TYPE STREQUAL "STATIC_LIBRARY")
    message(FATAL_ERROR "UEOPT_QT_STATIC=ON requires a static Qt5 installation, not DLL import libraries.")
  endif()
  if(NOT TARGET Qt5::QWindowsIntegrationPlugin)
    message(FATAL_ERROR "Static Qt5 must provide Qt5::QWindowsIntegrationPlugin.")
  endif()
  # QtBase's exported .prl metadata references MinGW .dll.a import archives
  # explicitly even for a static Qt build. Redirect those three optional
  # dependencies to their real static archives, without editing the SDK or
  # replacing the user's installed dynamic Qt.
  get_filename_component(UEOPT_MINGW_BIN "${CMAKE_CXX_COMPILER}" DIRECTORY)
  get_filename_component(UEOPT_MINGW_LIB "${UEOPT_MINGW_BIN}/../lib" ABSOLUTE)
  foreach(ueopt_lib IN ITEMS double-conversion md4c zstd)
    if(NOT EXISTS "${UEOPT_MINGW_LIB}/lib${ueopt_lib}.a")
      message(FATAL_ERROR "Missing static MinGW dependency: ${UEOPT_MINGW_LIB}/lib${ueopt_lib}.a")
    endif()
  endforeach()
  get_property(ueopt_imported_targets DIRECTORY PROPERTY IMPORTED_TARGETS)
  set(ueopt_replaced_count 0)
  foreach(ueopt_imported_target IN LISTS ueopt_imported_targets)
    foreach(ueopt_link_property IN ITEMS
        INTERFACE_LINK_LIBRARIES IMPORTED_LINK_INTERFACE_LIBRARIES
        IMPORTED_LINK_INTERFACE_LIBRARIES_RELEASE
        IMPORTED_LINK_DEPENDENT_LIBRARIES
        IMPORTED_LINK_DEPENDENT_LIBRARIES_RELEASE)
      get_target_property(ueopt_link_value "${ueopt_imported_target}" "${ueopt_link_property}")
      if(NOT ueopt_link_value OR ueopt_link_value MATCHES "-NOTFOUND$")
        continue()
      endif()
      set(ueopt_static_link_value "${ueopt_link_value}")
      foreach(ueopt_lib IN ITEMS double-conversion md4c zstd)
        string(REPLACE "lib${ueopt_lib}.dll.a"
          "lib${ueopt_lib}.a" ueopt_static_link_value "${ueopt_static_link_value}")
      endforeach()
      if(NOT ueopt_static_link_value STREQUAL ueopt_link_value)
        set_property(TARGET "${ueopt_imported_target}"
          PROPERTY "${ueopt_link_property}" "${ueopt_static_link_value}")
        math(EXPR ueopt_replaced_count "${ueopt_replaced_count} + 1")
      endif()
    endforeach()
  endforeach()
  if(ueopt_replaced_count EQUAL 0)
    message(WARNING "No Qt imported link properties required static dependency substitution.")
  else()
    message(STATUS "Converted ${ueopt_replaced_count} Qt imported link properties to static MinGW dependencies.")
  endif()
  # A static Qt build cannot discover its platform plugin via a DLL directory.
  foreach(ueopt_target IN ITEMS
      UEOptimizerQt UEOptimizerQtSliderSmoke UEOptimizerQtSmoke UEOptimizerQtFullUiSmoke
      UEOptimizerQtNavigationSmoke)
    # Qt's imported plugin target supplies Q_IMPORT_PLUGIN via INTERFACE_SOURCES.
    target_link_libraries(${ueopt_target} PRIVATE Qt5::QWindowsIntegrationPlugin)
  endforeach()
endif()

if(UEOPT_QT_PREVIEW_NEWER AND TARGET Qt5::qmake AND NOT UEOPT_QT_STATIC)
  get_target_property(UEOPT_QT_QMAKE Qt5::qmake IMPORTED_LOCATION)
  get_filename_component(UEOPT_QT_BINDIR "${UEOPT_QT_QMAKE}" DIRECTORY)
  file(TO_NATIVE_PATH "${UEOPT_QT_BINDIR}" UEOPT_QT_BINDIR_WIN)
  execute_process(COMMAND "${UEOPT_QT_QMAKE}" -query QT_INSTALL_PLUGINS
    OUTPUT_VARIABLE UEOPT_QT_PLUGINS
    OUTPUT_STRIP_TRAILING_WHITESPACE
    COMMAND_ERROR_IS_FATAL ANY)
  add_custom_command(TARGET UEOptimizerQt POST_BUILD
    COMMAND powershell -NoProfile -ExecutionPolicy Bypass
      -File "${CMAKE_CURRENT_SOURCE_DIR}/tools/PackagePreview.ps1"
      -BuildDir "${CMAKE_CURRENT_BINARY_DIR}"
      -QtBin "${UEOPT_QT_BINDIR}"
      -QtPlugins "${UEOPT_QT_PLUGINS}"
    VERBATIM)
  configure_file(run-preview.cmd.in
    "${CMAKE_CURRENT_BINARY_DIR}/launch-OptiUE.cmd" @ONLY)
elseif(UEOPT_QT_STATIC)
  configure_file(run-preview.cmd.in
    "${CMAKE_CURRENT_BINARY_DIR}/launch-OptiUE.cmd" @ONLY)
endif()
