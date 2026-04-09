$ErrorActionPreference = "Stop"
$repo = "D:\Programming\Projects\thought_forge_cpp"
$release = Join-Path $repo "release"
$katex = Join-Path $repo "KaTeX"
$zip = Join-Path $repo "thoughtforge.zip"

if (Test-Path $katex) {
    Remove-Item -Path $katex -Recurse -Force
    Write-Host "Removed: $katex"
} else {
    Write-Host "Not found: $katex"
}

if (Test-Path $zip) {
    Remove-Item -Path $zip -Force
}

Compress-Archive -Path $release -DestinationPath $zip -CompressionLevel Optimal
Write-Host "Created: $zip"
