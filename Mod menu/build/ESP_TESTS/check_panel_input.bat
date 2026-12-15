@echo off
setlocal
pushd "%~dp0"
call "..\..\tools\ambiente_cpp.cmd" >nul
if errorlevel 1 exit /b 1
set "objects=..\lan-native\dxgi_lan.dir\Release"
cl /nologo /std:c++17 /MD /O2 /Gy /EHsc /utf-8 /DWIN32_LEAN_AND_MEAN /DNOMINMAX /I..\..\deps\imgui /I..\..\deps\minhook\include panel_input_test.cpp /link /OPT:REF %objects%\imgui*.obj %objects%\buffer.obj %objects%\hook.obj %objects%\trampoline.obj %objects%\hde*.obj %objects%\lan_race.obj ws2_32.lib iphlpapi.lib d3d11.lib d3dcompiler.lib dxgi.lib dxguid.lib user32.lib gdi32.lib imm32.lib
if errorlevel 1 exit /b 1
panel_input_test.exe
set mouse=%errorlevel%
panel_input_test.exe f1
if errorlevel 1 exit /b %errorlevel%
exit /b %mouse%
