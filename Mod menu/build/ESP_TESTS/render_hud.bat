@echo off
setlocal
pushd "%~dp0"
call "..\..\tools\ambiente_cpp.cmd" >nul
if errorlevel 1 exit /b 1
set "objects=..\lan-native\dxgi_lan.dir\Release"
cl /nologo /std:c++17 /MD /O2 /Gy /EHsc /utf-8 /DWIN32_LEAN_AND_MEAN /DNOMINMAX /I..\..\deps\imgui /I..\..\deps\minhook\include hud_preview.cpp /link /OPT:REF %objects%\imgui*.obj %objects%\buffer.obj %objects%\hook.obj %objects%\trampoline.obj %objects%\hde*.obj %objects%\lan_race.obj %objects%\log.obj %objects%\esp_service.obj %objects%\performance*.obj %objects%\telemetry*.obj %objects%\panels_performance.obj bcrypt.lib psapi.lib pdh.lib wbemuuid.lib ole32.lib oleaut32.lib ws2_32.lib iphlpapi.lib d3d11.lib d3dcompiler.lib dxgi.lib dxguid.lib user32.lib gdi32.lib imm32.lib
if errorlevel 1 exit /b 1
hud_preview.exe
exit /b %errorlevel%
