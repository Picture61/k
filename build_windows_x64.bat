@echo off
REM Gereken: Visual Studio 2022 (Desktop development with C++), CMake 3.22+, Git
cmake -B build -G "Visual Studio 17 2022" -A x64
if errorlevel 1 goto :err
cmake --build build --config Release --parallel
if errorlevel 1 goto :err
echo.
echo Bitti. VST3 dosyasi:
echo   build\MBsonic_artefacts\Release\VST3\MBsonic.vst3
echo Bunu su klasore kopyala (yonetici izni gerekir):
echo   C:\Program Files\Common Files\VST3
echo Test icin bagimsiz uygulama:
echo   build\MBsonic_artefacts\Release\Standalone\MBsonic.exe
pause
exit /b 0
:err
echo HATA olustu.
pause
exit /b 1
