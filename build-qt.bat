@echo off
setlocal EnableExtensions
cd /d "%~dp0" || exit /b 1

rem 32-bit is the default; --x64 keeps the existing 64-bit build available.
set "UEOPT_TARGET=x86"
set "UEOPT_NO_PAUSE=0"
:arguments
if "%~1"=="" goto :configured
if /i "%~1"=="--x64" (
  set "UEOPT_TARGET=x64"
) else if /i "%~1"=="--x86" (
  set "UEOPT_TARGET=x86"
) else if /i "%~1"=="--no-pause" (
  set "UEOPT_NO_PAUSE=1"
) else (
  echo ERROR: Unknown argument: %~1
  goto :failed
)
shift
goto :arguments

:configured
if not defined UEOPT_MINGW_ROOT (
  if /i "%UEOPT_TARGET%"=="x86" (
    set "UEOPT_MINGW_ROOT=C:\msys64\mingw32"
  ) else (
    set "UEOPT_MINGW_ROOT=C:\msys64\mingw64"
  )
)
if not defined UEOPT_QT_ROOT set "UEOPT_QT_ROOT=%UEOPT_MINGW_ROOT%"

if not exist "%UEOPT_MINGW_ROOT%\bin\g++.exe" (
  echo ERROR: MinGW for %UEOPT_TARGET% not found in "%UEOPT_MINGW_ROOT%".
  goto :failed
)
if not exist "%UEOPT_MINGW_ROOT%\bin\windres.exe" (
  echo ERROR: windres.exe is required to embed the application icon.
  goto :failed
)
set "UEOPT_COMPILER_ARCH="
for /f "delims=" %%A in ('"%UEOPT_MINGW_ROOT%\bin\g++.exe" -dumpmachine') do set "UEOPT_COMPILER_ARCH=%%A"
if /i "%UEOPT_TARGET%"=="x86" (
  echo %UEOPT_COMPILER_ARCH% | findstr /i /b "i686" >nul
) else (
  echo %UEOPT_COMPILER_ARCH% | findstr /i /b "x86_64" >nul
)
if errorlevel 1 (
  echo ERROR: The compiler architecture does not match %UEOPT_TARGET%: %UEOPT_COMPILER_ARCH%.
  goto :failed
)

if not exist "%UEOPT_QT_ROOT%\lib\cmake\Qt5Widgets\Qt5WidgetsConfig.cmake" (
  echo ERROR: Qt5 Widgets for %UEOPT_TARGET% was not found at "%UEOPT_QT_ROOT%".
  echo Install a matching 32-bit Qt5 SDK, including Widgets and Concurrent.
  echo Qt x64 libraries cannot be used for an x86 executable.
  echo Set UEOPT_QT_ROOT to the 32-bit Qt installation if it is elsewhere.
  goto :failed
)
if not exist "%UEOPT_QT_ROOT%\lib\cmake\Qt5Concurrent\Qt5ConcurrentConfig.cmake" (
  echo ERROR: The matching Qt5 Concurrent development component is missing.
  goto :failed
)
if not exist "%UEOPT_QT_ROOT%\bin\Qt5Core.dll" (
  echo ERROR: The matching Qt5Core.dll runtime is missing.
  goto :failed
)
set "PATH=%UEOPT_MINGW_ROOT%\bin;%UEOPT_QT_ROOT%\bin;%PATH%"
where cmake >nul 2>&1
if errorlevel 1 (
  echo ERROR: CMake was not found.
  goto :failed
)
where ninja >nul 2>&1
if errorlevel 1 (
  echo ERROR: Ninja was not found.
  goto :failed
)
if /i "%UEOPT_TARGET%"=="x86" (
  set "UEOPT_PE_FORMAT=pei-i386"
) else (
  set "UEOPT_PE_FORMAT=pei-x86-64"
)
"%UEOPT_MINGW_ROOT%\bin\objdump.exe" -f "%UEOPT_QT_ROOT%\bin\Qt5Core.dll" | findstr /i /c:"%UEOPT_PE_FORMAT%" >nul
if errorlevel 1 (
  echo ERROR: The installed Qt5Core.dll is not %UEOPT_TARGET%: "%UEOPT_QT_ROOT%".
  goto :failed
)

rem Optional override permits builds without touching an already-running EXE.
if not defined UEOPT_BUILD_DIR set "UEOPT_BUILD_DIR=build-qt-release-%UEOPT_TARGET%"
set "UEOPT_RC_COMPILER=%UEOPT_MINGW_ROOT:\=/%/bin/windres.exe"
echo Building OptiUE %UEOPT_TARGET% (-O2, -static) with embedded icon...
cmake -S src/qt -B "%UEOPT_BUILD_DIR%" -G Ninja ^
  -DCMAKE_BUILD_TYPE=Release ^
  "-DCMAKE_CXX_COMPILER=%UEOPT_MINGW_ROOT%\bin\g++.exe" ^
  "-DCMAKE_RC_COMPILER=%UEOPT_RC_COMPILER%" ^
  "-DCMAKE_PREFIX_PATH=%UEOPT_QT_ROOT%" ^
  -DUEOPT_QT_PREVIEW_NEWER=ON
if errorlevel 1 goto :failed

cmake --build "%UEOPT_BUILD_DIR%" --parallel 4
if errorlevel 1 goto :failed
if not exist "%UEOPT_BUILD_DIR%\OptiUE.exe" goto :failed
"%UEOPT_MINGW_ROOT%\bin\objdump.exe" -f "%UEOPT_BUILD_DIR%\OptiUE.exe" | findstr /i /c:"%UEOPT_PE_FORMAT%" >nul
if errorlevel 1 (
  echo ERROR: The output EXE architecture does not match %UEOPT_TARGET%.
  goto :failed
)
echo.
echo Build completed: %CD%\%UEOPT_BUILD_DIR%\OptiUE.exe
echo This executable is %UEOPT_TARGET%; Windows XP compatibility is not guaranteed.
if "%UEOPT_NO_PAUSE%"=="0" pause
exit /b 0

:failed
echo.
echo ERROR: UEOptimizer Qt build failed.
if "%UEOPT_NO_PAUSE%"=="0" pause
exit /b 1
