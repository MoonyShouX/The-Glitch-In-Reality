$vcvars = (Get-ChildItem "C:\Program Files*" -Recurse -Filter "vcvarsall.bat" -ErrorAction SilentlyContinue | Select-Object -First 1).FullName
if (-not $vcvars) {
    Write-Error "vcvarsall.bat tidak ditemukan!"
    exit 1
}
Write-Output "Menggunakan MSVC environment dari: $vcvars"
$cmdLine = "`"$vcvars`" x64 && cl.exe tgr.cpp TileMap.cpp MatrixRain.cpp Enemy.cpp Player.cpp Game.cpp /I C:/SFML-3.1.0/include /link /LIBPATH:C:/SFML-3.1.0/lib sfml-graphics.lib sfml-window.lib sfml-system.lib /out:tgr.exe"
cmd.exe /c $cmdLine
if ($LASTEXITCODE -eq 0) {
    Write-Output "Kompilasi berhasil! tgr.exe telah diperbarui."
} else {
    Write-Error "Kompilasi gagal dengan exit code $LASTEXITCODE"
    exit $LASTEXITCODE
}
