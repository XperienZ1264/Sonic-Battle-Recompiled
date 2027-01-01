# Prepara y compila Sonic Battle PC a partir de TU propia ROM.
#   .\preparar.ps1                          -> solo herramientas
#   .\preparar.ps1 -Rom X.gba -Bios Y.bin   -> herramientas + juego
param(
    [string]$Base = "$env:USERPROFILE\SonicBattleRecompiled",   # ruta corta: Windows falla con rutas largas
    [string]$Rom, [string]$Bios,
    [string]$Msys = 'C:\msys64\clang64',
    [int]$Jobs = [Math]::Max(2, [int]($env:NUMBER_OF_PROCESSORS / 2)),
    [string]$Toml = 'game.toml', [switch]$Prueba)
$ErrorActionPreference = 'Stop'
$EngineRev = '80f1fcbb69ebceefba49834d6a1d5cbd8dc680c1'
$UiRev     = '36d229fa934627a2403198de3c595175386c5d73'
$RomSha    = '8cf4fbbe73f6b1907ab9997caab4c4e7d9708937'
$BiosSha   = '300c20df6731a33952ded8c436f7f186d25d3492'

function Run([string]$Log, [string]$Exe, [string[]]$Params) {
    $path = "$Base\logs\$Log.log"
    $old = $ErrorActionPreference; $ErrorActionPreference = 'Continue'
    & $Exe @Params *>> $path
    $code = $LASTEXITCODE; $ErrorActionPreference = $old
    if ($code -ne 0) { Get-Content $path -Tail 25; throw "Fallo '$Log' (codigo $code). Registro: $path" }
}
function Assert-Sha([string]$File, [string]$Expected, [string]$What) {
    if (-not (Test-Path -LiteralPath $File)) { throw "No existe: $File" }
    $got = (Get-FileHash -LiteralPath $File -Algorithm SHA1).Hash.ToLower()
    if ($got -ne $Expected) { throw "$What no coincide. Esperado $Expected, obtenido $got" }
}
function Get-Source([string]$Name, [string]$Url, [string]$Rev) {
    if (-not (Test-Path "$Base\$Name\.git")) {
        Run $Name git @('init','-q',"$Base\$Name")
        Run $Name git @('-C',"$Base\$Name",'remote','add','origin',$Url)
    }
    $head = (& git -C "$Base\$Name" rev-parse -q --verify HEAD | Out-String).Trim()
    if ($head -ne $Rev) {
        Run $Name git @('-C',"$Base\$Name",'fetch','-q','--depth','1','origin',$Rev)
        Run $Name git @('-C',"$Base\$Name",'checkout','-q','--detach',$Rev)
    }
    Run $Name git @('-C',"$Base\$Name",'submodule','update','--init','--recursive','--depth','1')
}

# Validar las entradas antes de descargar o compilar nada.
if (-not $Prueba) {
    if ($Rom)  { Assert-Sha $Rom $RomSha 'La ROM (USA Rev. 0)' }
    if ($Bios) { Assert-Sha $Bios $BiosSha 'El BIOS de GBA' }
}
foreach ($t in 'clang.exe','clang++.exe','ninja.exe') {
    if (-not (Test-Path "$Msys\bin\$t")) { throw "Falta $t en $Msys\bin" }
}
New-Item -ItemType Directory -Force "$Base\logs","$Base\src" | Out-Null
$env:PATH = "$Base\deps\bin;$Msys\bin;$env:PATH"
$b = $Base.Replace('\','/'); $m = $Msys.Replace('\','/')
$tool = @('-G','Ninja',"-DCMAKE_MAKE_PROGRAM=$m/bin/ninja.exe",'-DCMAKE_BUILD_TYPE=Release',
    "-DCMAKE_C_COMPILER=$m/bin/clang.exe","-DCMAKE_CXX_COMPILER=$m/bin/clang++.exe",
    "-DCMAKE_RC_COMPILER=$m/bin/llvm-windres.exe","-DCMAKE_C_FLAGS=-ffile-prefix-map=$b=.","-DCMAKE_CXX_FLAGS=-ffile-prefix-map=$b=.")

Write-Host '1/4 Codigo fuente'
Get-Source 'gbarecomp' 'https://github.com/RetroPortingToolKit/gbarecomp.git' $EngineRev
Get-Source 'recomp-ui' 'https://github.com/mstan/recomp-ui.git' $UiRev

# Cambios propios sobre el motor (pantalla completa, resolucion, 16:9 y menos uso de GPU).
$patch = "$PSScriptRoot\parches\pantalla.patch"
$old = $ErrorActionPreference; $ErrorActionPreference = 'Continue'
& git -C "$Base\gbarecomp" apply --ignore-whitespace --reverse --check $patch *> $null
$applied = $LASTEXITCODE -eq 0; $ErrorActionPreference = $old
if (-not $applied) {
    # Una version anterior del parche impediria aplicar esta: se guarda y se parte del original.
    & git -C "$Base\gbarecomp" diff "--output=$Base\logs\motor-anterior.patch" -- src CMakeLists.txt
    Run gbarecomp git @('-C',"$Base\gbarecomp",'checkout','-q','--','src','CMakeLists.txt')
    foreach ($f in 'hdr_output.cpp','hdr_output.h','screen_filter_shader.h','surround_output.h','lockstep.cpp','lockstep.h') {
        Remove-Item "$Base\gbarecomp\src\runtime\$f" -Force -ErrorAction SilentlyContinue
    }
    Run gbarecomp git @('-C',"$Base\gbarecomp",'apply','--ignore-whitespace',$patch)
}

Write-Host '2/4 zlib y SDL2'
if (-not (Test-Path "$Base\deps\lib\libzlibstatic.a")) {
    if (-not (Test-Path "$Base\zlib\.git")) { Run zlib git @('clone','-q','--depth','1','-b','v1.3.1','https://github.com/madler/zlib.git',"$Base\zlib") }
    Run zlib cmake (@('-S',"$b/zlib",'-B',"$b/zlib-b","-DCMAKE_INSTALL_PREFIX=$b/deps") + $tool)
    Run zlib cmake @('--build',"$b/zlib-b",'--parallel',"$Jobs"); Run zlib cmake @('--install',"$b/zlib-b")
}
if (-not (Test-Path "$Base\deps\lib\libSDL2.dll.a")) {
    Run sdl2 cmake (@('-S',"$b/gbarecomp/platform/android/third_party/SDL",'-B',"$b/sdl-b","-DCMAKE_INSTALL_PREFIX=$b/deps",'-DSDL_TEST=OFF') + $tool)
    Run sdl2 cmake @('--build',"$b/sdl-b",'--parallel',"$Jobs"); Run sdl2 cmake @('--install',"$b/sdl-b")
}
$libs = @("-DCMAKE_PREFIX_PATH=$b/deps","-DSDL2_INCLUDE_DIR=$b/deps/include/SDL2","-DSDL2_LIBRARY=$b/deps/lib/libSDL2.dll.a",
    "-DZLIB_INCLUDE_DIR=$b/deps/include","-DZLIB_LIBRARY=$b/deps/lib/libzlibstatic.a",'-DGBARECOMP_COMPILER_CACHE=OFF')

Write-Host '3/4 Generador'
$gen = "$Base\gbarecomp\bc\gba_recompile.exe"
if (-not (Test-Path $gen)) {
    Run generador cmake (@('-S',"$b/gbarecomp",'-B',"$b/gbarecomp/bc") + $tool + $libs)
    Run generador cmake @('--build',"$b/gbarecomp/bc",'--target','gba_recompile','--parallel',"$Jobs")
}
if (-not $Rom) { Write-Host "Herramientas listas en $Base. Falta tu ROM: usa -Rom y -Bios."; return }

Write-Host '4/4 Juego'
foreach ($f in 'CMakeLists.txt','game.toml','minijuego.toml','src\minijuego.cpp','src\minijuego.h','src\minijuego.py','src\game_entry.cpp','src\panoramico.cpp','src\panoramico.h','src\escenario.cpp','src\escenario.h','src\opciones.cpp','src\opciones.h','src\dialogos.cpp','src\dialogos.h','src\rotulos.cpp','src\rotulos.h','src\dos_jugadores.cpp','src\dos_jugadores.h','src\red.cpp','src\red.h','src\trigono.h','src\supersonic.cpp','src\supersonic.h','src\supersonic_efectos.h') { Copy-Item "$PSScriptRoot\$f" "$Base\$f" -Force }
$out = if ($Prueba) { 'build-prueba' } else { 'build' }
$cfg = @('-S',$b,'-B',"$b/$out","-DGBARECOMP_ROM=$((Resolve-Path -LiteralPath $Rom).Path.Replace('\','/'))",
    "-DGBARECOMP_RECOMPILER=$($gen.Replace('\','/'))","-DGAME_TOML=$($Toml.Replace('\','/'))",
    "-DGBARECOMP_MINGW_RUNTIME_BIN=$m/bin","-DGBARECOMP_BUILD_PROFILE=release","-DPRUEBA_TECNICA=$(if ($Prueba) {'ON'} else {'OFF'})")
if ($Bios) { $cfg += "-DGBARECOMP_BIOS=$((Resolve-Path -LiteralPath $Bios).Path.Replace('\','/'))" }
Run $out cmake ($cfg + $tool + $libs)
Run $out cmake @('--build',"$b/$out",'--target','SonicBattlePC','--parallel',"$Jobs")
foreach ($d in "$Base\deps\bin\SDL2.dll","$Msys\bin\libc++.dll","$Msys\bin\libunwind.dll","$Msys\bin\libwinpthread-1.dll") {
    if (Test-Path $d) { Copy-Item $d "$Base\$out" -Force }
}
Write-Host "Listo: $Base\$out\SonicBattlePC.exe"
