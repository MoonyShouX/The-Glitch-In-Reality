@echo off
for /d %%i in ("C:\Program Files*") do (
    if exist "%%~i\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvarsall.bat" (
        call "%%~i\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvarsall.bat" x64
        goto env_ok
    )
)
echo Gagal menginisialisasi MSVC environment.
exit /b 1

:env_ok
cl.exe tgr.cpp TileMap.cpp MatrixRain.cpp Enemy.cpp Player.cpp Game.cpp /I C:/SFML-3.1.0/include /link /LIBPATH:C:/SFML-3.1.0/lib sfml-graphics.lib sfml-window.lib sfml-system.lib /out:tgr.exe
if %errorlevel% neq 0 (
    echo Kompilasi gagal.
    exit /b %errorlevel%
)
echo Kompilasi berhasil! tgr.exe telah diperbarui.
