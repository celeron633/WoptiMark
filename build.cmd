@echo off
setlocal
cd /d "%~dp0"
rem The benchmark uses MSVC inline x86 assembly.
call "C:\Program Files\Microsoft Visual Studio\18\Enterprise\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
if not exist obj mkdir obj
rc /nologo /i src\resources /fo obj\WoptiMark.res src\resources\WoptiMark.rc || exit /b 1
pushd obj
set "Z=..\third_party\zlib-1.3.1"
cl /nologo /O2 /MT /c /I%Z% %Z%\adler32.c %Z%\compress.c %Z%\crc32.c %Z%\deflate.c ^
  %Z%\inffast.c %Z%\inflate.c %Z%\inftrees.c %Z%\trees.c %Z%\uncompr.c %Z%\zutil.c || exit /b 1
set "S=..\src"
cl /nologo /O2 /MT /EHsc /std:c++17 /utf-8 /DNOMINMAX /I%Z% /I%S% /MP /c ^
  %S%\main.cpp %S%\core\reference.cpp %S%\benchmarks\cpu.cpp %S%\benchmarks\disk.cpp ^
  %S%\graphics\bitmap.cpp %S%\graphics\capture.cpp %S%\graphics\capabilities.cpp %S%\graphics\renderer.cpp %S%\graphics\display.cpp ^
  %S%\ui\drawing.cpp %S%\ui\gui.cpp %S%\ui\machines.cpp %S%\tests\self_test.cpp || exit /b 1
link /nologo /subsystem:console /out:..\WoptiMark-cli.exe ^
  main.obj reference.obj cpu.obj disk.obj bitmap.obj capture.obj capabilities.obj renderer.obj display.obj ^
  drawing.obj gui.obj machines.obj self_test.obj WoptiMark.res ^
  adler32.obj compress.obj crc32.obj deflate.obj inffast.obj inflate.obj inftrees.obj trees.obj uncompr.obj zutil.obj ^
  user32.lib gdi32.lib d3d9.lib || exit /b 1
copy /y ..\WoptiMark-cli.exe ..\WoptiMark.exe >nul || exit /b 1
editbin /nologo /subsystem:windows ..\WoptiMark.exe
exit /b %errorlevel%
