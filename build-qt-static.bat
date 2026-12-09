@echo off
setlocal EnableExtensions
cd /d "%~dp0" || exit /b 1

set "UEOPT_NO_PAUSE=0"
:arguments
if "%~1"=="" goto :configured
if /i "%~1"=="--no-pause" (
  set "UEOPT_NO_PAUSE=1"
) else (
  echo ERROR: Unknown argument: %~1
  goto :failed
)
shift
goto :arguments

:configured
if not defined UEOPT_QT_STATIC_PREFIX set "UEOPT_QT_STATIC_PREFIX=%CD%\build-deps\qt5-static-5.15.16\install"
set "UEOPT_MINGW_ROOT=C:\msys64\mingw32"
if not defined UEOPT_BUILD_DIR set "UEOPT_BUILD_DIR=build-qt-static-release-x86"
if not exist "%UEOPT_QT_STATIC_PREFIX%\lib\libQt5Core.a" (
  echo ERROR: Qt5 x86 static libraries not yet installed in:
  echo   %UEOPT_QT_STATIC_PREFIX%
  goto :failed
)
if not exist "%UEOPT_MINGW_ROOT%\bin\g++.exe" goto :failed
if not exist "%UEOPT_MINGW_ROOT%\bin\windres.exe" goto :failed
rem Do not attempt to replace an executable that the user has open.
powershell -NoProfile -Command "$exe=[IO.Path]::GetFullPath('%UEOPT_BUILD_DIR%\OptiUE.exe'); $running=@(Get-CimInstance Win32_Process | Where-Object { $_.Name -eq 'OptiUE.exe' -and $_.ExecutablePath -and [string]::Equals($_.ExecutablePath,$exe,[StringComparison]::OrdinalIgnoreCase) }); if($running.Count -gt 0){ Write-Error ('OptiUE.exe is running: ' + $exe + '; use a different UEOPT_BUILD_DIR.'); exit 1 }"
if errorlevel 1 goto :failed
set "PATH=%UEOPT_MINGW_ROOT%\bin;%UEOPT_QT_STATIC_PREFIX%\bin;%PATH%"
set "UEOPT_RC_COMPILER=%UEOPT_MINGW_ROOT:\=/%/bin/windres.exe"
echo Building OptiUE x86 with separate static Qt5...
cmake -S src/qt -B "%UEOPT_BUILD_DIR%" -G Ninja ^
  -DCMAKE_BUILD_TYPE=Release ^
  "-DCMAKE_CXX_COMPILER=%UEOPT_MINGW_ROOT%\bin\g++.exe" ^
  "-DCMAKE_RC_COMPILER=%UEOPT_RC_COMPILER%" ^
  "-DCMAKE_PREFIX_PATH=%UEOPT_QT_STATIC_PREFIX%" ^
  -DUEOPT_QT_STATIC=ON ^
  -DUEOPT_QT_PREVIEW_NEWER=ON
if errorlevel 1 goto :failed
cmake --build "%UEOPT_BUILD_DIR%" --parallel 6
if errorlevel 1 goto :failed
if not exist "%UEOPT_BUILD_DIR%\OptiUE.exe" goto :failed
"%UEOPT_MINGW_ROOT%\bin\objdump.exe" -f "%UEOPT_BUILD_DIR%\OptiUE.exe" | findstr /i /c:"pei-i386" >nul
if errorlevel 1 goto :failed
"%UEOPT_MINGW_ROOT%\bin\objdump.exe" -p "%UEOPT_BUILD_DIR%\OptiUE.exe" | findstr /i /r /c:"DLL Name: lib.*\.dll" /c:"DLL Name: Qt5.*\.dll" >nul
if not errorlevel 1 (
  echo ERROR: The supposedly static OptiUE.exe still imports a non-system runtime DLL.
  goto :failed
)
echo Packaging portable OptiUE.exe without debug symbols...
powershell -NoProfile -ExecutionPolicy Bypass -File "src\qt\tools\PackageStatic.ps1" ^
  -BuildDir "%UEOPT_BUILD_DIR%" ^
  -OutputDir "dist\OptiUE-portable-x86" ^
  -MinGWBin "%UEOPT_MINGW_ROOT%\bin"
if errorlevel 1 goto :failed
echo Build completed: %CD%\%UEOPT_BUILD_DIR%\OptiUE.exe
echo Portable release: %CD%\dist\OptiUE-portable-x86\OptiUE.exe
if "%UEOPT_NO_PAUSE%"=="0" pause
exit /b 0

:failed
echo ERROR: OptiUE static Qt5 x86 build failed.
if "%UEOPT_NO_PAUSE%"=="0" pause
exit /b 1
