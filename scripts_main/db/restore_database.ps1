# restore_database.ps1 — restaura um backup gerado pelo backup_database.ps1 e confere com o manifesto.
#
# Uso:
#   .\scripts_main\db\restore_database.ps1 backups\db\umbra_eternum_2026-12-05_1530.zip
#   .\scripts_main\db\restore_database.ps1 dump.sql -Database umbra_eternum_teste
#
# ATENÇÃO: se o banco de destino já tiver tabelas, ele é APAGADO e recriado.
# O script pede para digitar o nome do banco antes (ou use -Force em automação).

[CmdletBinding()]
param(
    [Parameter(Position = 0)]
    [string]$BackupFile,
    [string]$Database,
    [string]$DbHost = "localhost",
    [int]$Port = 3306,
    [string]$User = "root",
    [string]$Password,
    [string]$MySqlBin,
    [switch]$Force
)

$ErrorActionPreference = "Stop"
. (Join-Path $PSScriptRoot "_db_common.ps1")
[Console]::OutputEncoding = [Text.Encoding]::UTF8

if (-not $BackupFile) {
    $BackupFile = (Read-Host "Arquivo do backup (.zip ou .sql)").Trim('"', ' ')
}
if (-not (Test-Path $BackupFile)) {
    throw "Arquivo não encontrado: $BackupFile"
}
$BackupFile = (Resolve-Path $BackupFile).Path

$bin = Resolve-UmbraMySqlBin $MySqlBin
$mysql = Join-Path $bin "mysql.exe"
$isMariaDb = ((& $mysql --version) -join " ") -match "MariaDB"
Write-Host "[restore] mysql: $bin"

# ---- Abrir o backup (.zip com dump + manifesto, ou .sql solto) ----
$workDir = $null
$manifest = $null
if ($BackupFile -match '\.zip$') {
    $workDir = Join-Path $env:TEMP ("umbra_restore_{0}" -f [Guid]::NewGuid().ToString("N"))
    Expand-Archive -Path $BackupFile -DestinationPath $workDir -Force
    $sqlPath = (Get-ChildItem $workDir -Filter "*.sql" | Select-Object -First 1).FullName
    $manifestFile = Get-ChildItem $workDir -Filter "*.manifest.json" | Select-Object -First 1
    if (-not $sqlPath) { throw "O .zip não contém um arquivo .sql." }
    if ($manifestFile) {
        $manifest = [IO.File]::ReadAllText($manifestFile.FullName, [Text.Encoding]::UTF8) | ConvertFrom-Json
    }
}
else {
    $sqlPath = $BackupFile
    $sidecar = [IO.Path]::ChangeExtension($BackupFile, ".manifest.json")
    if (Test-Path $sidecar) {
        $manifest = [IO.File]::ReadAllText($sidecar, [Text.Encoding]::UTF8) | ConvertFrom-Json
    }
}

if ($manifest) {
    $hash = (Get-FileHash $sqlPath -Algorithm SHA256).Hash
    if ($hash -ne $manifest.dump_sha256) {
        throw "O dump não bate com o manifesto (SHA-256 diferente): arquivo corrompido ou trocado."
    }
    Write-Host ("[restore] Backup de '{0}' em {1} ({2}, {3} tabelas)" -f $manifest.database, $manifest.created_at,
        $manifest.server_version, $manifest.table_count)
}
else {
    Write-Warning "[restore] Sem manifesto: a restauração roda, mas sem conferência de linhas."
}

if (-not $Database) {
    $Database = if ($manifest) { $manifest.database } else { "umbra_eternum" }
}
if ($Database -notmatch '^[A-Za-z0-9_]+$') {
    throw "Nome de banco inválido: $Database"
}

$charset = if ($manifest -and $manifest.charset) { $manifest.charset } else { "utf8mb4" }
$collation = if ($manifest -and $manifest.collation) { $manifest.collation } else { "utf8mb4_unicode_ci" }
if ($isMariaDb -and $collation -match '_0900_') {
    # MariaDB não tem as collations 0900 do MySQL 8.
    Write-Warning "[restore] Collation $collation não existe no MariaDB; usando utf8mb4_unicode_ci no banco."
    $collation = "utf8mb4_unicode_ci"
}

$plain = Get-UmbraPlainPassword $Password
$optFile = New-UmbraMySqlOptionFile $DbHost $Port $User $plain
$plain = $null

try {
    $existing = [int](Invoke-UmbraMySqlQuery $mysql $optFile ("SELECT COUNT(*) FROM information_schema.tables " +
        "WHERE table_schema='$Database'"))[0]
    if ($existing -gt 0 -and -not $Force) {
        Write-Host ""
        Write-Host "O banco '$Database' em ${DbHost}:$Port já tem $existing tabelas e será APAGADO e recriado." -ForegroundColor Yellow
        $confirm = Read-Host "Digite o nome do banco para confirmar"
        if ($confirm -ne $Database) {
            Write-Host "[restore] Cancelado."
            return
        }
    }

    Write-Host "[restore] Recriando '$Database' ($charset / $collation)..."
    Invoke-UmbraMySqlQuery $mysql $optFile ("DROP DATABASE IF EXISTS ``$Database``; " +
        "CREATE DATABASE ``$Database`` CHARACTER SET $charset COLLATE $collation;") | Out-Null

    Write-Host "[restore] Importando o dump (pode levar alguns minutos)..."
    $argLine = "`"--defaults-extra-file=$optFile`" --default-character-set=utf8mb4 $Database"
    $proc = Start-Process -FilePath $mysql -ArgumentList $argLine -RedirectStandardInput $sqlPath `
        -NoNewWindow -Wait -PassThru
    if ($proc.ExitCode -ne 0) {
        throw "Importação falhou (código $($proc.ExitCode)). Veja o erro do mysql acima."
    }

    if (-not $manifest) {
        Write-Host "[restore] OK (sem manifesto para conferir)."
        return
    }

    # ---- Conferência: tabelas e linhas iguais às do backup ----
    $counts = Get-UmbraTableRowCounts $mysql $optFile $Database
    $missing = @()
    $diff = @()
    foreach ($t in $manifest.tables) {
        if (-not $counts.Contains($t.name)) {
            $missing += $t.name
        }
        elseif ([int64]$counts[$t.name] -ne [int64]$t.rows) {
            $diff += ("{0}: backup {1}, restaurado {2}" -f $t.name, $t.rows, $counts[$t.name])
        }
    }
    if ($missing.Count -eq 0 -and $diff.Count -eq 0) {
        Write-Host ("[restore] OK: {0} tabelas, todas com a mesma quantidade de linhas do backup." -f $manifest.tables.Count) -ForegroundColor Green
        return
    }
    if ($missing.Count -gt 0) {
        Write-Host ("[restore] Tabelas faltando: {0}" -f ($missing -join ", ")) -ForegroundColor Red
    }
    foreach ($line in $diff) {
        Write-Host "[restore] Linhas diferentes -> $line" -ForegroundColor Yellow
    }
    exit 2
}
finally {
    Remove-UmbraMySqlOptionFile $optFile
    if ($workDir -and (Test-Path $workDir)) {
        Remove-Item $workDir -Recurse -Force -ErrorAction SilentlyContinue
    }
}
