param(
  [Parameter(Mandatory = $true)]
  [string]$BackendRoot
)

$ErrorActionPreference = 'Stop'
$version = '24.24.0'
# Pinned from the official signed release checksums:
# https://nodejs.org/en/blog/release/v24.24.0
$archives = @{
  x64 = @{
    ArchiveSha256 = '97cde0e6f2bfc44422cdb37ea507ca06f257b8bd70852ee532d44684e46561fc'
    NodeSha256 = '48d1892809ac34d21aed7b21b3fbf6d6a4273b34a6637215e02f2d8fcefcb38e'
  }
  arm64 = @{
    ArchiveSha256 = 'e182bd1026a6811c5ef22d8380dcc0bbb78006f752ee911f830f9b418e0da22f'
    NodeSha256 = 'd195496fd982b3eb399836039a4e94a110c887aa500d33ac3e4c0a4f347de096'
  }
}

function OwnChild([string]$parent, [string]$candidate) {
  $root = [IO.Path]::GetFullPath($parent).TrimEnd('\', '/')
  $child = [IO.Path]::GetFullPath($candidate)
  if ([IO.Path]::GetDirectoryName($child) -ne $root) {
    throw 'The local runtime path is outside the backend folder.'
  }
  return $child
}

function IsReparsePoint([string]$candidate) {
  if (-not (Test-Path -LiteralPath $candidate)) { return $false }
  $item = Get-Item -LiteralPath $candidate -Force
  return ($item.Attributes -band [IO.FileAttributes]::ReparsePoint) -ne 0
}

function MatchesHash([string]$file, [string]$expected) {
  if (-not (Test-Path -LiteralPath $file -PathType Leaf)) { return $false }
  $stream = [IO.File]::OpenRead($file)
  $sha = [Security.Cryptography.SHA256]::Create()
  try {
    $actual = [BitConverter]::ToString($sha.ComputeHash($stream)).Replace('-', '').ToLowerInvariant()
    return $actual -eq $expected
  } finally {
    $sha.Dispose()
    $stream.Dispose()
  }
}

function ValidNode([string]$directory, [hashtable]$checksums, [string]$architecture) {
  if (IsReparsePoint $directory) { return $false }
  $node = Join-Path $directory 'node.exe'
  if (-not (MatchesHash $node $checksums.NodeSha256) -or
      -not (Test-Path -LiteralPath (Join-Path $directory 'npm.cmd') -PathType Leaf) -or
      -not (Test-Path -LiteralPath (Join-Path $directory 'node_modules\npm\bin\npm-cli.js') -PathType Leaf)) {
    return $false
  }
  # The binary is executed only after its own hash (and, for a fresh install,
  # the complete official archive hash) has been verified.
  $identity = & $node -p 'process.version.concat(String.fromCharCode(58),process.arch)'
  return $LASTEXITCODE -eq 0 -and $identity -eq "v$version`:$architecture"
}

$step = 'prepare'
$download = $null
$stage = $null
try {
  $project = [IO.Path]::GetFullPath($BackendRoot).TrimEnd('\', '/')
  if (-not (Test-Path -LiteralPath (Join-Path $project 'start.js') -PathType Leaf)) {
    throw 'This is not a Native Store backend folder.'
  }
  $runtime = OwnChild $project (Join-Path $project '.runtime')
  if (IsReparsePoint $runtime) { throw 'The local runtime folder is a link.' }
  if (-not (Test-Path -LiteralPath $runtime)) {
    New-Item -ItemType Directory -Path $runtime | Out-Null
  }
  $nodeDirectory = OwnChild $runtime (Join-Path $runtime 'node')
  $detected = if ($env:PROCESSOR_ARCHITEW6432) {
    $env:PROCESSOR_ARCHITEW6432
  } else { $env:PROCESSOR_ARCHITECTURE }
  $architecture = switch ($detected.ToUpperInvariant()) {
    'AMD64' { 'x64' }
    'ARM64' { 'arm64' }
    default { throw 'Only Windows x64 and ARM64 are supported.' }
  }
  $checksums = $archives[$architecture]
  if (Test-Path -LiteralPath $nodeDirectory) {
    if (ValidNode $nodeDirectory $checksums $architecture) { exit 0 }
    throw 'The existing local Node runtime is incomplete or modified.'
  }

  $name = "node-v$version-win-$architecture.zip"
  $url = "https://nodejs.org/dist/v$version/$name"
  $id = [guid]::NewGuid().ToString('N')
  $download = OwnChild $runtime (Join-Path $runtime "download-$id.zip")
  $stage = OwnChild $runtime (Join-Path $runtime "stage-$id")
  $step = 'download'
  [Console]::Error.WriteLine("Downloading official Node.js $version for Windows $architecture...")
  Invoke-WebRequest -Uri $url -OutFile $download -UseBasicParsing -TimeoutSec 180
  $step = 'hash'
  if (-not (MatchesHash $download $checksums.ArchiveSha256)) {
    throw 'The Node archive did not match its pinned SHA-256.'
  }
  [Console]::Error.WriteLine('Download verified. Installing local runtime...')
  $step = 'extract'
  New-Item -ItemType Directory -Path $stage | Out-Null
  Add-Type -AssemblyName System.IO.Compression.FileSystem
  [IO.Compression.ZipFile]::ExtractToDirectory($download, $stage)
  $source = OwnChild $stage (Join-Path $stage "node-v$version-win-$architecture")
  if (-not (ValidNode $source $checksums $architecture)) {
    throw 'The extracted Node runtime is incomplete.'
  }
  if (Test-Path -LiteralPath $nodeDirectory) {
    throw 'Another launcher already created the local Node runtime.'
  }
  Move-Item -LiteralPath $source -Destination $nodeDirectory
  [Console]::Error.WriteLine('Local Node.js is ready. Starting Native Store...')
} catch {
  switch ($step) {
    'download' { [Console]::Error.WriteLine('Could not download Node.js. Check internet access and try again.') }
    'hash' { [Console]::Error.WriteLine('Node.js download failed SHA-256 verification. Nothing was installed.') }
    'extract' { [Console]::Error.WriteLine('Could not install the verified Node.js archive. Check free disk space and try again.') }
    default { [Console]::Error.WriteLine('Could not prepare local Node.js. Check the backend folder and try again.') }
  }
  exit 1
} finally {
  if ($download -and (Test-Path -LiteralPath $download)) {
    Remove-Item -LiteralPath $download -Force
  }
  if ($stage -and (Test-Path -LiteralPath $stage)) {
    $checked = OwnChild $runtime $stage
    if (-not (IsReparsePoint $checked)) {
      Remove-Item -LiteralPath $checked -Recurse -Force
    }
  }
}
