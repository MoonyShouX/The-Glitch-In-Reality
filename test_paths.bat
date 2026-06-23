@echo off
for /d %%i in ("C:\Program Files*") do (
    echo Checking "%%i"
    if exist "%%i\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvarsall.bat" (
        echo Found: "%%i\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvarsall.bat"
    ) else (
        echo Not found in "%%i"
    )
)
