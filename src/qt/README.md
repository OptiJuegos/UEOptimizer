# Qt Widgets migration (modern and UE3 interfaces)

The Qt frontend is the only application executable built from this workspace.
It retains the original Unreal detector, local game library, text catalog,
graphics-option definitions, and safe Engine.ini reader/writer.

## Embedded UI assets

`embedded.qrc` compiles `background.png`, `opti-logo.png`, `optiue.png`,
the two Inter fonts and their license, `qt-theme.qss`, `strings/es.json`
and `engine-detection.json` into `OptiUE.exe`. All runtime UI
references use `:/ueopt/...`. The Qt packager removes loose copies of
these assets from the build output. The backend continues to support
external JSON files in non-Qt tools.
Game icons, saved libraries, presets, and game INIs remain user-owned files.
Qt and MinGW DLLs plus `platforms/qwindows.dll` are still needed for this
dynamic Qt build; a single-file executable requires a compatible static Qt.

Migrated:
- OptiProjects colors, Inter fonts, wallpaper, home page, and saved game list
- Executable selection and Unreal-engine verification before opening settings
- Rescan, manual INI folder selection, file list and return-to-home navigation
- UE4/UE5 profiles (Ultra, Balanced, Quality), main graphic switches, output and
  internal resolution, fullscreen, VSync, dynamic resolution, FPS, scalability
- Effect toggles, film grain, FXAA slider (0 through 5), directional shadow
  distance and global distance-field resolution as discrete sliders
- Advanced settings: view distance, shadows, particles, anisotropy, postprocess,
  Nanite, PSO cache, async loading, streaming, texture pool, grass and foliage
- UE3 profiles, recognized resolution/Fullscreen controls, supported graphic
  switches, numeric quality controls, texture LOD cap
- UE3 uses the original RmlUi input and display calculations for all nine
  sliders (screen output/internal resolution, anisotropy, particles, detail,
  draw distance, both shadow resolutions and the global texture-group LOD).
  Numeric INI values outside the displayed marker choices remain unchanged
  until dragged, with explicit restoration of the detected value
- UE3 graphics sections, visibility warnings and experimental-effect Keep
  controls mirror the original RmlUi grouping. The MaxLODSize slider retains
  its mixed texture-group state and its cross-group safety warning
- UE3 reapplies the detected INI baseline after Apply and Restore, so a second
  edit uses the actual saved/restored values. Fullscreen shows the detected or
  pending mode and has a Keep action without any implicit write
- UE3 rereads SystemSettings.ini before Preview and Apply. Externally removed
  keys, incomplete ResX/ResY pairs, absent Fullscreen and invalid/missing
  texture groups discard only their incompatible pending edits. Existing
  controls become disabled until supported again, and valid edits remain staged
- File previews, preset import/export, save confirmation and restore backups
- Saving via existing backend with Engine.ini and GameUserSettings.ini
  coordinated by the Qt page, and native UE3 settings backup logic
- Opening a game executable supplied as the first command-line argument
- Opening a saved game scans its executable and INI locations in a worker.
  The game library stays responsive and shows a loading message until the
  result is ready; obsolete requests cannot replace the current settings.
- RmlUi-style home library rows with separate icon, game name, executable path,
  and open-settings action; full welcome and library descriptions
- The settings screen identifies the selected executable above the optimization
  header, including its saved-library name/icon when available and its full path.
  The INI change preview is the last card, following the detected files
- Modern graphic effects, the five basic graphic switches and advanced controls
  show Spanish explanations instead of raw CVar identifiers. Technical keys
  remain accessible as tooltips and unchanged in the backend writer
  The shared Spanish catalog also keeps UE3 descriptions free of technical
  prefixes. Anisotropy (1/2/4/8/16x), fog grid (8/16/32/64 px),
  detail mode and final color quality use discrete Qt sliders with read-only
  detected values and explicit Revert actions. GI and reflection methods
  remain categorical selectors; binary options retain their switches.
- Profile cards with title, secondary description, and selected-state styling
  shared by UE3 and UE4/UE5; matching section headings, preview, file cards,
  dock instructions, and internal resolution grouping
- Output resolution slider uses the original RmlUi choices; custom resolutions
  remain visible and unchanged until selected. Screen-mode, RHI and FPS choice
  buttons match RmlUi while preserving custom numeric inputs
- Scalability uses RmlUi's four quality buttons per category and quick quality
  profiles. Missing categories display their visual default without writing,
  and detected level 4 is preserved. Each changed row can restore its original
  detected value
- UE4/UE5 options share a single graphics card with Shadows, Antialiasing,
  Fog, Visual Effects, Distances and Quality, and Experimental subsections.
  Their titles are centered and enlarged, with separators between groups.
  Memory and Quality follows the graphics card before PSO and Additional
  Settings. The five duplicated performance switches no longer appear under
  engine logging; the backend contracts remain unchanged.
  The former advanced graphics sections are merged into this card; film grain
  and FXAA use consistent row spacing. All graphical descriptions, including
  named labels used by smoke tests, use the same small hint style and aligned
  row margins. ParticleLightQuality remains supported
  by the backend but is not displayed among the initial graphical options
- The shadow-distance and global distance-field sliders show exact raw
  detected values outside their choices; dragging opts in and Revert clears
  only the pending selection without changing the INI
- Modern games also have optional skeletal mesh and particle LOD sliders
  (0 through 10), material quality (Low/Medium/High), translucent lighting
  resolution (24/32/48/64) and a translucent lighting blur switch. MipBias
  supports 0 through 10. Extreme values are manual opt-in, not preset changes;
  the game may limit or ignore them depending on its cooked assets and renderer.
- Experimental UE5 methods expose GI and reflection selection (0, 1, 2),
  plus Lumen reflection and high-quality translucent reflection switches.
  UE4 has the classic atmosphere control (r.Atmosphere). Unsupported engine
  generations do not expose these engine-specific choices. Texture streaming
  controls are grouped under Memory and Quality. View distance can reach 2%,
  shadow resolution 32 pixels, and foliage density 10%; all are manual opt-in.
- Other advanced settings remain in separate PSO, memory and Additional
  Settings/engine logging cards. Texture pool, MipBias,
  grass and foliage use discrete sliders instead of Keep/choice buttons. They
  show the exact detected value even when it is outside the slider choices,
  never stage a write on initialization, and show Revert only after an edit.
  The antialiasing method sits inside the graphics card and retains its
  categorical choice buttons and non-writing Keep action
- Engine logging has Keep, Warnings, Errors and Minimal buttons. An existing
  Core.Log Global value remains read-only until explicitly selected, including
  when applying unrelated settings
- PSO background mode uses Keep/Mode 2 buttons, and the five asynchronous
  loading/PSO sliders show exact detected values with a Keep action. Values
  outside the supported range are labeled and not clamped on disk.
- The single checkable "Compilación ASYNC de shaders" button stages five
  related settings together: async pipeline compilation, background PSO
  cache/mode, asynchronous shader compilation and shader compiler workers.
  Unchecking it cancels that batch without writing files. Shader build
  settings may be ignored by packaged games.
- The independent checkable "Desactivar diagnóstico de fallos de GPU" control
  stages the seven GPUCrash and Aftermath CVars at 0. It displays how many
  values are detected, does not change anything before Apply, updates only
  existing overrides in ConsoleVariables/RendererSettings, and uses the same
  byte-exact INI backup/restore workflow. Disabling these diagnostics makes
  GPU crash investigation harder and does not fix crashes.
- The optional "Procesamiento paralelo (experimental)" button stages all 64
  supplied r.Parallel* keys as 1, while preserving other selected tweaks.
  It reads existing values without writing them, updates only matching
  preexisting RendererSettings/ConsoleVariables overrides on Apply, and
  supports cancelling the selection, preview and byte-exact backup restore.
  These names are not guaranteed to be supported by packaged UE4/UE5 games;
  the option is not part of automatic optimization presets.
- Optional streaming controls follow the PSO sliders with Keep/Off/On buttons,
  matching the original RmlUi grouping and preserving unset INI keys

The Qt UI uses the established backend validation and only enables settings
for recognized Unreal games. Categorical methods remain Qt selectors; numeric
settings generally use sliders. Preview screenshots in the build folder are
visual checks, not a pixel-accurate comparison to the former RmlUi frontend.
The full UI smoke test can optionally save a scalability-card screenshot when
`UEOPT_QT_CAPTURE_QUALITY` is set to an output PNG path.
Set `UEOPT_QT_CAPTURE_ADVANCED` to save a screenshot of the memory card.
Set `UEOPT_QT_CAPTURE_GRAPHICS` to save the unified graphics card and its
subsections during the temporary-INI smoke test.
Set `UEOPT_QT_CAPTURE_LOGGING` or `UEOPT_QT_CAPTURE_PSO` to save the corresponding
advanced card during the same temporary-INI smoke test.
Set `UEOPT_QT_CAPTURE_UE3` to capture UE3 graphic sections with temporary
values, including nonstandard draw distance and mixed texture LOD groups.
Set `UEOPT_QT_CAPTURE_UE3_SCREEN` to capture the UE3 resolution and Fullscreen
card with detected settings and read-only status.
UE3 controls not present when the page was first opened require reopening the
settings page if a game later adds those keys; existing controls are refreshed
in place after external INI edits.

## Development preview

An isolated static Qt5 x86 alternative is supported by `build-qt-static.bat`,
using `build-deps/qt5-static-5.15.16/install`. It is intentionally separate
from the existing dynamic Qt preview. It requires a locally compiled static
QtBase with Core, Gui, Widgets, Concurrent and the Windows platform plugin.
The Qt CMake package imports the Windows plugin using `Q_IMPORT_PLUGIN`;
the build skips runtime Qt DLL packaging. The validated Qt 5.15.16 x86 static
SDK is configured without ICU, using built-in PNG, JPEG, FreeType and HarfBuzz.
The project's static-only CMake mode replaces three explicit MinGW DLL import
archives exported by Qt's CMake metadata with `libdouble-conversion.a`,
`libmd4c.a` and `libzstd.a` without modifying the installed toolchain.
The 35 MB `build-qt-static-release-x86/OptiUE.exe` imports Windows system
DLLs only and all three Qt smoke suites pass with just Windows on `PATH`.
The separate `dist/OptiUE-portable-x86/OptiUE.exe` is stripped of unneeded
symbols and checked against the original imports and PE icon resources.
Neither executable requires external Qt UI resources or runtime DLLs.
All Qt sliders on UE3, UE4 and UE5 pages use QtJumpSlider: mouse wheel input
is ignored (so parent scroll areas can scroll), a click anywhere on the
track jumps directly to that position, and clicking or dragging the thumb
still works normally. No change is staged without explicit slider input.
The QtJumpSliderSmoke regression covers track endpoints, midpoint, wheel,
handle dragging, track dragging, nonzero ranges and reversed direction.
UE3's draw-distance slider now permits 0.75x to 2.00x (0.05 increments),
but preserves existing values below 0.75x on load. Seven additional
experimental SystemSettings booleans are optional and never inserted when
missing: bAllowDetailShadows, bAllowTranslucency,
bAllowParticleShadows, CompositeDynamicLights, AdvancedDepthOfField,
bAllowPostProcessing and FilteredDistortion. bDrawDynamicPrimitives is not
editable and its original value is preserved. They are manual-only: no
automatic preset changes. Regression tests cover preview, backup, restore,
invalid/missing keys, and an optional temporary copy of a real UE3 INI.
Static linking changes Qt open-source licensing compliance: distributors
must respect applicable LGPL/GPL terms, including access to required sources
and a way to relink modified LGPL Qt components when applicable.

`build-qt.bat` now selects **32-bit (x86)** by default, using a separate
`build-qt-release-x86` directory. Set `UEOPT_QT_ROOT` to a matching
32-bit Qt5 SDK (Widgets/Concurrent), if not installed in
`C:\msys64\mingw32`. The script checks compiler, DLL and EXE architectures;
it stops with a diagnostic when Qt x86 is missing.
`build-qt.bat --x64` preserves the older x64 build in
`build-qt-release-x64`. The app icon is sourced from the root
`optiue.png` and embedded into Windows executables as `optiue.ico`.

The development environment has Qt 5.15.17 x64 and now also Qt 5.15.16 x86.
The 32-bit version was successfully compiled and verified as PE32 with an
embedded Windows icon and a bundled Qt runtime. All three Qt smoke suites
(graphics, full UI and navigation) pass on x86. Neither Qt5 version on this
machine establishes compatibility with Windows XP.
This preview checks the Qt Widgets frontend but is **not** a Windows XP build.
From UEOptimizer/:

```powershell
$env:PATH = "C:\msys64\mingw64\bin;$env:PATH"
cmake -S src/qt -B build-qt-full-preview -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=C:/msys64/mingw64/bin/g++.exe -DCMAKE_PREFIX_PATH=C:/msys64/mingw64 -DUEOPT_QT_PREVIEW_NEWER=ON
cmake --build build-qt-full-preview -j 4
./build-qt-full-preview/UEOptimizerQtSmoke.exe
./build-qt-full-preview/UEOptimizerQtFullUiSmoke.exe
./build-qt-full-preview/launch-OptiUE.cmd
```

The preview build packages the required Qt and MinGW runtime DLLs, plus the
Windows platform plugin in `platforms/qwindows.dll`. After building, the
`OptiUE.exe` can be launched directly from its build directory.
The generated launcher also runs with the bundled runtime. It shows a
console message if UEOptimizer exits with an error.
MinGW Release uses `-O2` and `-static` for the application and smoke-test
binaries; Qt5 DLLs remain dynamic and may still require `libwinpthread-1.dll`.

The independent Qt build requires Qt 5.6.3 by default. The
`UEOPT_QT_PREVIEW_NEWER` option explicitly permits a newer Qt for development.
To validate the intended Windows XP SP3 x86 target, install Qt 5.6.3 x86,
configure with its matching compiler/ABI, build a 32-bit executable and check
PE imports, bundled Qt platform plugins, and startup in an XP VM. The existing
C++17/std::filesystem backend needs a compatible XP-capable toolchain; a Qt
version check alone does not establish XP compatibility.
