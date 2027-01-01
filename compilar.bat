@echo off
rem compilar.bat : gera "ISS Deluxe HD.exe" e "instala.exe" na pasta saida
setlocal
cd /d "%~dp0"
set "BIN="
if defined LLVM_MINGW set "BIN=%LLVM_MINGW%\bin"
if not defined BIN if exist "%USERPROFILE%\.local\share\retcomm\toolchains\cmake-clang-v1\latest\bin\x86_64-w64-mingw32-clang++.exe" set "BIN=%USERPROFILE%\.local\share\retcomm\toolchains\cmake-clang-v1\latest\bin"
if not defined BIN for /f "delims=" %%i in ('where x86_64-w64-mingw32-clang++.exe 2^>nul') do if not defined BIN set "BIN=%%~dpi."
if not exist "%BIN%\x86_64-w64-mingw32-clang++.exe" goto semcomp
if not exist saida mkdir saida
set "COM=-std=c++20 -municode -mwindows -static -DUNICODE -D_UNICODE -D_WIN32_WINNT=0x0A00 -DWINVER=0x0A00 -DNTDDI_VERSION=0x0A000006"
echo Icone...
pushd instalador
"%BIN%\x86_64-w64-mingw32-windres.exe" rec.rc -O coff -o ..\saida\rec.o || (popd & goto erro)
popd
echo Jogo... leva cerca de um minuto
"%BIN%\x86_64-w64-mingw32-clang++.exe" %COM% -O3 -march=x86-64-v3 -ffast-math -w -o "saida\ISS Deluxe HD.exe" fonte\principal.cpp saida\rec.o -ld3d11 -ldxgi -ld3dcompiler_47 -ldinput8 -lxinput1_4 -ldxguid -lmfuuid -lole32 -luuid -lwinmm -luser32 -lgdi32 -lwindowscodecs -lcabinet || goto erro
echo Instalador...
"%BIN%\x86_64-w64-mingw32-clang++.exe" %COM% -O2 -w -o saida\instala.exe instalador\instala.cpp saida\rec.o -lcabinet -lole32 -luuid -lshell32 -luser32 -lgdi32 -lcomctl32 -lbcrypt -ladvapi32 || goto erro
echo.
echo PRONTO. Os programas estao na pasta saida.
if not "%1"=="/quieto" pause
exit /b 0
:semcomp
echo Nao achei o compilador llvm-mingw. Veja o LEIA-PRIMEIRO.txt
if not "%1"=="/quieto" pause
exit /b 2
:erro
echo.
echo ERRO ao compilar. Veja a mensagem acima.
if not "%1"=="/quieto" pause
exit /b 1
