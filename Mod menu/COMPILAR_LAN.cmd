@echo off
setlocal
pushd "%~dp0" || exit /b 1
call "tools\ambiente_cpp.cmd" || goto :requirements
where cmake >nul 2>&1 || goto :requirements
if not exist "build\gen\proxy.def" goto :generate
if not exist "build\gen\proxy_stubs.asm" goto :generate
if exist "build\gen\proxy_names.h" goto :configure
:generate
powershell.exe -NoProfile -File "tools\gen_proxy.ps1" || goto :failed
:configure
cmake -S . -B build\lan-native -A x64 || goto :failed
cmake --build build\lan-native --config Release --target dxgi_lan test_speed_kmh test_vehicle_session test_lan_race --parallel 4 || goto :failed
build\lan-native\Release\test_speed_kmh.exe || goto :failed
build\lan-native\Release\test_vehicle_session.exe || goto :failed
build\lan-native\Release\test_lan_race.exe || goto :failed
echo [OK] Testes concluidos. DLL em build\B2V13_LAN\dxgi.dll. O jogo permanece inalterado.
popd
exit /b 0
:requirements
echo Instale o Visual Studio ou Build Tools com C++ x64, SDK do Windows e CMake.
:failed
echo [ERRO] Confira a primeira mensagem de erro acima.
popd
exit /b 1
