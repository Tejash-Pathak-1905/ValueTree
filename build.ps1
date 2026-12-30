# Optional: rebuild the browser module after editing the C algorithms.
param([string]$Zig = 'zig')
$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
try {
    $sources = (Get-ChildItem algorithms/*.c).FullName
    $exports = @(
        'clear_tree', 'set_leaf', 'build_tree', 'compare_trees', 'visited_node', 'node_hash',
        'trace_dependencies', 'reached_stage', 'edge_stage',
        'clear_queue', 'enqueue', 'dequeue', 'queued_id',
        'reset_examples', 'add_example', 'train', 'decision'
    )
    $flags = $exports | ForEach-Object { "-Wl,--export=$_" }
    & $Zig cc -target wasm32-freestanding -Oz -nostdlib '-Wl,--no-entry' $flags $sources -o dist/algorithms.wasm
    if ($LASTEXITCODE -ne 0) { throw 'C compilation failed' }
    $bytes = [IO.File]::ReadAllBytes((Join-Path $PWD 'dist/algorithms.wasm'))
    $encoded = [Convert]::ToBase64String($bytes)
    [IO.File]::WriteAllText((Join-Path $PWD 'dist/runtime.js'), "// Generated from algorithms/*.c by build.ps1`nconst compiledAlgorithms = '$encoded';`n")
    Remove-Item -LiteralPath 'dist/algorithms.wasm'
} finally { Pop-Location }
