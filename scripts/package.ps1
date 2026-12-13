# Build first with build.cmd. The runtime expects data/ beside the executables.
$ErrorActionPreference = 'Stop'
Push-Location (Join-Path $PSScriptRoot '..')
try {
    New-Item -ItemType Directory -Path dist -Force | Out-Null
    Copy-Item -LiteralPath 'third_party/zlib-1.3.1/LICENSE' -Destination 'dist/LICENSE-zlib.txt'
    $files = 'WoptiMark.exe','WoptiMark-cli.exe','README.md','LICENSE','dist/LICENSE-zlib.txt','data','docs'
    Compress-Archive -LiteralPath $files -DestinationPath 'dist/WoptiMark.zip' -Force
} finally {
    Pop-Location
}
