@echo off
setlocal
cd /d "%~dp0.."
call "C:\Program Files\Microsoft Visual Studio\18\Enterprise\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
if not exist obj mkdir obj
cl /nologo /MT /EHsc /std:c++17 /utf-8 /DNOMINMAX /Isrc /Fo:obj\ src\tools\makeicon.cpp src\ui\drawing.cpp user32.lib gdi32.lib /Fe:obj\makeicon.exe || exit /b 1
obj\makeicon.exe
