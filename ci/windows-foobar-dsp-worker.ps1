$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$sourceDir = Join-Path $root 'build\foobar-dsp-host'
$revision = 'bb4456b66b3673a7cdeb18cd1a3a570f232706bc'
$patch = Join-Path $PSScriptRoot 'foobar-dsp-worker.patch'

function Invoke-Tool($executable, [string[]]$arguments) {
    & $executable @arguments
    if ($LASTEXITCODE -ne 0) { throw "$executable exited with code $LASTEXITCODE" }
}

if (!(Test-Path -LiteralPath $sourceDir)) {
    Invoke-Tool git @('clone', '--filter=blob:none', '--no-checkout',
        'https://github.com/cwilliams5/foobar-dsp-host.git', $sourceDir)
    Invoke-Tool git @('-C', $sourceDir, 'sparse-checkout', 'set', 'host', 'sdk')
    Invoke-Tool git @('-C', $sourceDir, 'checkout', '--detach', $revision)
}
$head = (git -C $sourceDir rev-parse HEAD).Trim()
if ($LASTEXITCODE -ne 0 -or $head -ne $revision) { throw 'Unexpected DSP worker revision' }

git -C $sourceDir apply --unidiff-zero --reverse --check $patch 2>$null
if ($LASTEXITCODE -ne 0) { Invoke-Tool git @('-C', $sourceDir, 'apply', '--unidiff-zero', $patch) }

$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$msbuild = & $vswhere -latest -products '*' -find 'MSBuild\**\Bin\MSBuild.exe' | Select-Object -First 1
if (!$msbuild) { throw 'Visual Studio MSBuild was not found' }
foreach ($relative in 'sdk/foobar2000/shared/shared.vcxproj', 'host/foo_dsp_host.vcxproj', 'host/ref_dsp/foo_dsp_ref.vcxproj') {
    Invoke-Tool $msbuild @((Join-Path $sourceDir $relative), '/nologo', '/m', '/v:m',
        '/p:Configuration=Release', '/p:Platform=x64', '/p:PlatformToolset=v143')
}

$workerDir = Join-Path $sourceDir 'host\build\x64\Release'
Copy-Item -LiteralPath (Join-Path $sourceDir 'sdk\foobar2000\shared\x64\Release\shared.dll') -Destination $workerDir
Copy-Item -LiteralPath (Join-Path $sourceDir 'LICENSE') -Destination $workerDir
Copy-Item -LiteralPath (Join-Path $sourceDir 'sdk\sdk-license.txt') -Destination $workerDir
Write-Output $workerDir
