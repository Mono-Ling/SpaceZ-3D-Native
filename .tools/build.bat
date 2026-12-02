@echo off
rem ============================================================================
rem  SpaceZ-3D-Native -- CMake + MSVC build entry point
rem
rem    .tools\build.bat [debug^|release^|relwithdebinfo^|clean^|wipe] [SIMD]
rem
rem    debug           configure + build Debug             [default]
rem    release         configure + build Release
rem    relwithdebinfo  optimized build that still carries debug symbols
rem    clean           remove build outputs, keep the .build cache
rem    wipe            delete the whole .build tree
rem
rem    SIMD:  NONE ^| SSE2 ^| AVX ^| AVX2 [default] ^| AVX512 ^| NATIVE
rem           omitted  -> reuse whatever is already cached in .build
rem
rem  Everything generated lands under .build:
rem    .build\bin\<Config>\SpaceZ-3D-Native.exe
rem    .build\lib\<Config>\SpaceZ_Core.lib
rem    .build\CMakeFiles\...        object files, compiler PDBs
rem
rem  Environment overrides:
rem    SPACEZ_GENERATOR   force a CMake generator, e.g. "Visual Studio 17 2022"
rem    SPACEZ_SIMD        same meaning as the SIMD argument
rem
rem  NOTE 1: this file must stay pure ASCII. cmd.exe parses batch files with the
rem  system ANSI code page and reads them in blocks, so UTF-8 Chinese comments can
rem  be split mid-character and then executed as commands. Long comments live in
rem  CMakeLists.txt / cmake\*.cmake instead, which are parsed as UTF-8.
rem
rem  NOTE 2: no vcvars/vsdevcmd call anywhere. The Visual Studio generator hands
rem  the environment to MSBuild itself, so this script works from a plain shell,
rem  from PowerShell, from VSCode and from a dev prompt alike.
rem ============================================================================

rem Plain setlocal on purpose: nothing here needs delayed expansion, and enabling it
rem would eat a literal "!" in a user path.
setlocal enableextensions

rem --- resolve the project root exactly once; no bare ..\ below this point ------
pushd "%~dp0.."
set "ROOT=%CD%"
set "BUILD=%ROOT%\.build"

rem --- layout guard: fail fast instead of building some other tree -------------
if not exist "%ROOT%\CMakeLists.txt" goto :bad_layout
if not exist "%ROOT%\Core"           goto :bad_layout
if not exist "%ROOT%\Debug"          goto :bad_layout

rem --- MSBuild trap -------------------------------------------------------------
rem  MSBuild copies the environment into a case-sensitive dictionary when it
rem  starts a tool. If both HTTPS_PROXY and https_proxy are present -- which
rem  happens when a proxy tool sets the system variables and a bash profile
rem  exports the lowercase spelling as well -- it dies with MSB6001
rem  "An item with the same key has already been added", and CMake then reports
rem  "No CMAKE_CXX_COMPILER could be found" pointing at nothing.
rem  Dropping both spellings is harmless here: a compile never uses the network.
rem  Delete the next line if your setup needs the proxy during the build.
for %%p in (HTTPS_PROXY HTTP_PROXY ALL_PROXY https_proxy http_proxy all_proxy) do set "%%p="

set "TASK=%~1"
if "%TASK%"=="" set "TASK=debug"
set "SIMD=%~2"
if not defined SIMD if defined SPACEZ_SIMD set "SIMD=%SPACEZ_SIMD%"

if /I "%TASK%"=="debug"          goto :build_debug
if /I "%TASK%"=="release"        goto :build_release
if /I "%TASK%"=="relwithdebinfo" goto :build_relwithdebinfo
if /I "%TASK%"=="clean"          goto :clean
if /I "%TASK%"=="wipe"           goto :wipe
goto :usage

:build_debug
set "CONFIG=Debug"
goto :build

:build_release
set "CONFIG=Release"
goto :build

:build_relwithdebinfo
set "CONFIG=RelWithDebInfo"
goto :build

:build
call :configure || goto :fail
echo [BUILD] configuration %CONFIG%
cmake --build "%BUILD%" --config %CONFIG% --parallel || goto :fail

rem The multi-config generators append <Config> below bin\, so the Debug and
rem Release executables never overwrite each other. If the generator ever puts it
rem somewhere else, say where instead of failing blind.
set "EXE=%BUILD%\bin\%CONFIG%\SpaceZ-3D-Native.exe"
if exist "%EXE%" goto :built_ok

set "FOUND="
for /r "%BUILD%\bin" %%f in (SpaceZ-3D-Native.exe) do if not defined FOUND set "FOUND=%%f"
if not defined FOUND goto :built_nowhere
echo [WARN] expected the executable at %EXE%
echo [OK] executable: %FOUND%
call :report_simd
goto :done

:built_nowhere
echo [ERROR] build finished but there is no SpaceZ-3D-Native.exe under
echo         %BUILD%\bin
echo         check CMAKE_RUNTIME_OUTPUT_DIRECTORY in CMakeLists.txt
goto :fail

:built_ok
echo.
echo [OK] executable: %EXE%
call :report_simd
goto :done

rem --- configure ---------------------------------------------------------------
rem  A cached build tree pins its generator and platform. Passing -G / -A again
rem  makes CMake abort with a generator mismatch, so they are only sent on the
rem  very first configure. SPACEZ_SIMD is forwarded only when it was asked for,
rem  so the cached value survives an ordinary "build.bat debug".
rem  -A x64 only makes sense for the Visual Studio generators.
:configure
set "SIMDARG="
if defined SIMD set "SIMDARG=-DSPACEZ_SIMD=%SIMD%"
set "GENARG="
set "PLATARG=-A x64"
if not defined SPACEZ_GENERATOR goto :cfg_shape
set "GENARG=-G "%SPACEZ_GENERATOR%""
echo %SPACEZ_GENERATOR%| findstr /I /C:"Visual Studio" >nul
if errorlevel 1 set "PLATARG="

:cfg_shape
if exist "%BUILD%\CMakeCache.txt" goto :cfg_reuse
echo [CONFIG] first configure into %BUILD%
cmake -S "%ROOT%" -B "%BUILD%" %GENARG% %PLATARG% %SIMDARG%
if errorlevel 1 exit /b 1
exit /b 0

:cfg_reuse
echo [CONFIG] reusing cached tree %BUILD%
cmake -S "%ROOT%" -B "%BUILD%" %SIMDARG%
if errorlevel 1 exit /b 1
exit /b 0

rem --- report the SIMD baseline that actually took effect ----------------------
:report_simd
if not exist "%BUILD%\CMakeCache.txt" exit /b 0
for /f "tokens=2 delims==" %%v in ('findstr /B /C:"SPACEZ_SIMD:STRING=" "%BUILD%\CMakeCache.txt"') do (
  echo [OK] SIMD baseline: %%v
)
exit /b 0

rem --- clean (outputs only, cache stays so the next build is incremental) ------
:clean
if not exist "%BUILD%\CMakeCache.txt" (
  echo [SKIP] no build tree at %BUILD%
  goto :done
)
for %%c in (Debug Release RelWithDebInfo) do cmake --build "%BUILD%" --config %%c --target clean >nul 2>&1
echo [OK] build outputs removed, cache kept. Use "build.bat wipe" to drop .build entirely.
goto :done

rem --- wipe -------------------------------------------------------------------
:wipe
rem Guard: this is the only destructive operation in the script, so it refuses to
rem run unless the target is exactly <project root>\.build
if /I not "%BUILD%"=="%ROOT%\.build" (
  echo [ERROR] refusing to delete unexpected path: %BUILD%
  goto :fail
)
if exist "%BUILD%" rd /s /q "%BUILD%"
echo [OK] removed %BUILD%
goto :done

rem --- diagnostics -------------------------------------------------------------
:bad_layout
echo [ERROR] unexpected directory layout under %ROOT%
echo         expected CMakeLists.txt, Core\ and Debug\ side by side
echo         (this script must live in ^<project root^>\.tools\)
goto :fail

:usage
echo usage: build.bat [debug^|release^|relwithdebinfo^|clean^|wipe] [SIMD]
echo   SIMD: NONE ^| SSE2 ^| AVX ^| AVX2 ^| AVX512 ^| NATIVE
goto :fail

:done
popd
endlocal
exit /b 0

:fail
popd
endlocal
exit /b 1
