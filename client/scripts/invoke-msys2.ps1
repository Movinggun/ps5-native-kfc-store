param(
    [Parameter(Position=0)]
    [string]$Command,
    [switch]$UseLlvm18
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$msys = Join-Path $root 'toolchains/msys64'
$bash = Join-Path $msys 'usr/bin/bash.exe'
$cygpath = Join-Path $msys 'usr/bin/cygpath.exe'
if (-not (Test-Path -LiteralPath $bash)) { throw "MSYS2 is not installed at $msys" }
if (-not (Test-Path -LiteralPath (Join-Path $root 'toolchains/ps5-payload-sdk'))) {
    throw 'The PS5 Payload SDK is not installed in toolchains/ps5-payload-sdk'
}
$posixRoot = (& $cygpath -u $root).Trim()
if ($LASTEXITCODE -ne 0 -or $posixRoot.Contains("'")) { throw 'Cannot safely convert workspace path' }
$env:MSYSTEM = 'CLANG64'
$env:CHERE_INVOKING = '1'
$setup = "cd '$posixRoot' && export PS5_PAYLOAD_SDK='$posixRoot/toolchains/ps5-payload-sdk' && "
if ($UseLlvm18) {
    $llvmClang = Join-Path $root 'toolchains/llvm18/bin/clang.exe'
    if (-not (Test-Path -LiteralPath $llvmClang)) { throw 'Portable LLVM 18 is missing' }
    $setup += "export PATH='$posixRoot/toolchains/llvm18/bin':`$PATH && "
    $setup += "export PS5_CLANG='$posixRoot/toolchains/llvm18/bin/clang.exe' && "
    $setup += 'export CXX=/clang64/bin/clang++ && '
}
if ($Command) {
    & $bash -lc ($setup + $Command)
} else {
    & $bash -lc ($setup + 'exec bash -i')
}
exit $LASTEXITCODE
