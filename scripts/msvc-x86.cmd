@echo off
rem Keep the x86 compiler environment in the calling build script.
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
set "WOPTI_VS="
if exist "%VSWHERE%" (
    for /f "usebackq delims=" %%I in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "WOPTI_VS=%%I"
)
if not defined WOPTI_VS (
    echo Visual Studio with MSVC x86/x64 tools was not found. 1>&2
    exit /b 1
)
call "%WOPTI_VS%\VC\Auxiliary\Build\vcvars32.bat" >nul
exit /b %errorlevel%
