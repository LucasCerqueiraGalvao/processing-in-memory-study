param(
    [string]$MainFile = "main.tex",
    [string]$OutDir = "saida"
)

$ErrorActionPreference = "Stop"

$projectRoot = Split-Path -Parent $MyInvocation.MyCommand.Path
Set-Location $projectRoot

$miktexBin = "C:\Users\Linus\AppData\Local\Programs\MiKTeX\miktex\bin\x64"
if ((Test-Path $miktexBin) -and ($env:PATH -notlike "*$miktexBin*")) {
    $env:PATH = "$miktexBin;$env:PATH"
}

if (-not (Test-Path -LiteralPath $OutDir)) {
    New-Item -ItemType Directory -Path $OutDir | Out-Null
}

if (Get-Command tectonic -ErrorAction SilentlyContinue) {
    tectonic -X compile $MainFile --synctex --keep-logs --keep-intermediates --outdir $OutDir
    if ($LASTEXITCODE -ne 0) {
        exit $LASTEXITCODE
    }
}
elseif (Get-Command pdflatex -ErrorAction SilentlyContinue) {
    pdflatex -interaction=nonstopmode "-output-directory=$OutDir" $MainFile | Out-Host
    $base = [System.IO.Path]::GetFileNameWithoutExtension($MainFile)
    Push-Location $OutDir
    try {
        bibtex $base | Out-Host
    }
    finally {
        Pop-Location
    }
    pdflatex -interaction=nonstopmode "-output-directory=$OutDir" $MainFile | Out-Host
    pdflatex -interaction=nonstopmode "-output-directory=$OutDir" $MainFile | Out-Host
    if ($LASTEXITCODE -ne 0) {
        exit $LASTEXITCODE
    }
}
else {
    throw "Nenhum compilador LaTeX foi encontrado. Instale o Tectonic ou um ambiente com pdflatex."
}

$baseName = [System.IO.Path]::GetFileNameWithoutExtension($MainFile)
$generatedPdf = Join-Path (Join-Path $projectRoot $OutDir) "$baseName.pdf"
$deliveryDir = Join-Path $projectRoot "..\entregaveis"
$deliveryPdf = Join-Path $deliveryDir "trabalho_escrito.pdf"

if (-not (Test-Path -LiteralPath $deliveryDir)) {
    New-Item -ItemType Directory -Path $deliveryDir | Out-Null
}

if (Test-Path -LiteralPath $generatedPdf) {
    Copy-Item -LiteralPath $generatedPdf -Destination $deliveryPdf -Force
    Write-Host "PDF atualizado em: $deliveryPdf"
    exit 0
}

throw "A compilacao terminou sem gerar o PDF esperado."
