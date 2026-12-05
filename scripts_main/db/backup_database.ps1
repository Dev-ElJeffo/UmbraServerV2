# backup_database.ps1 — backup completo do banco (estrutura + dados + procedures/triggers/eventos).
#
# Uso:
#   .\scripts_main\db\backup_database.ps1                      # backups\db\umbra_eternum_AAAA-MM-DD_HHMM.zip
#   .\scripts_main\db\backup_database.ps1 -SchemaOnly          # só estrutura em scripts_main\db\schema_umbra_eternum.sql (versionável)
#   .\scripts_main\db\backup_database.ps1 -Keep 20 -OutputDir D:\UmbraBackups
#
# Senha: -Password, variável MYSQL_ROOT_PASSWORD ou pergunta escondida. Nunca é mostrada.
# O .zip leva o dump (.sql) e o manifesto (.manifest.json: tabelas, linhas, versão, charset).
# Restaurar: .\scripts_main\db\restore_database.ps1 <arquivo.zip>

[CmdletBinding()]
param(
    [string]$Database = "umbra_eternum",
    [string]$DbHost = "localhost",
    [int]$Port = 3306,
    [string]$User = "root",
    [string]$Password,
    [string]$MySqlBin,
    [string]$OutputDir,
    [int]$Keep = 10,
    [switch]$SchemaOnly,
    [switch]$KeepSql
)

$ErrorActionPreference = "Stop"
. (Join-Path $PSScriptRoot "_db_common.ps1")
[Console]::OutputEncoding = [Text.Encoding]::UTF8

if ($Database -notmatch '^[A-Za-z0-9_]+$') {
    throw "Nome de banco inválido: $Database"
}

$repoRoot = Get-UmbraRepoRoot
$bin = Resolve-UmbraMySqlBin $MySqlBin
$mysqldump = Join-Path $bin "mysqldump.exe"
$mysql = Join-Path $bin "mysql.exe"
$dumpVersion = (& $mysqldump --version) -join " "
$isMariaDb = $dumpVersion -match "MariaDB"
Write-Host "[backup] mysqldump: $bin"

$plain = Get-UmbraPlainPassword $Password
$optFile = New-UmbraMySqlOptionFile $DbHost $Port $User $plain
$plain = $null

try {
    $schemaRow = Invoke-UmbraMySqlQuery $mysql $optFile ("SELECT DEFAULT_CHARACTER_SET_NAME, DEFAULT_COLLATION_NAME " +
        "FROM information_schema.SCHEMATA WHERE SCHEMA_NAME='$Database'")
    if ($schemaRow.Count -eq 0) {
        throw "Banco '$Database' não existe em ${DbHost}:$Port."
    }
    $schemaCols = $schemaRow[0] -split "`t"
    $serverVersion = (Invoke-UmbraMySqlQuery $mysql $optFile "SELECT VERSION()")[0]

    $commonArgs = @(
        "--defaults-extra-file=$optFile",
        "--default-character-set=utf8mb4",
        "--routines", "--triggers", "--events",
        "--no-tablespaces",
        "--hex-blob"
    )
    if (-not $isMariaDb) {
        $commonArgs += "--set-gtid-purged=OFF"
    }

    if ($SchemaOnly) {
        # Só estrutura: sem dados, sem data no cabeçalho e sem AUTO_INCREMENT=N (diff limpo no git).
        $schemaPath = Join-Path $PSScriptRoot "schema_$Database.sql"
        $tmp = "$schemaPath.tmp"
        & $mysqldump @commonArgs "--no-data" "--skip-dump-date" "--result-file=$tmp" $Database
        if ($LASTEXITCODE -ne 0) { throw "mysqldump falhou (código $LASTEXITCODE)." }
        $text = [IO.File]::ReadAllText($tmp, [Text.Encoding]::UTF8)
        $text = [Regex]::Replace($text, ' AUTO_INCREMENT=\d+', '')
        Write-UmbraUtf8File $schemaPath $text
        Remove-Item $tmp -Force
        $tableCount = ([Regex]::Matches($text, '(?m)^CREATE TABLE')).Count
        Write-Host ("[backup] Schema OK: {0} ({1} tabelas)" -f $schemaPath, $tableCount)
        return
    }

    if (-not $OutputDir) {
        $OutputDir = Join-Path $repoRoot "backups\db"
    }
    New-Item -ItemType Directory -Force -Path $OutputDir | Out-Null
    $stamp = Get-Date -Format "yyyy-MM-dd_HHmm"
    $baseName = "${Database}_$stamp"
    $sqlPath = Join-Path $OutputDir "$baseName.sql"
    $manifestPath = Join-Path $OutputDir "$baseName.manifest.json"
    $zipPath = Join-Path $OutputDir "$baseName.zip"

    Write-Host "[backup] Contando linhas por tabela..."
    $counts = Get-UmbraTableRowCounts $mysql $optFile $Database

    Write-Host "[backup] Gerando dump de '$Database' ($($counts.Count) tabelas)..."
    # --single-transaction: cópia consistente sem travar as tabelas InnoDB (a zone pode ficar no ar).
    & $mysqldump @commonArgs "--single-transaction" "--quick" "--result-file=$sqlPath" $Database
    if ($LASTEXITCODE -ne 0) { throw "mysqldump falhou (código $LASTEXITCODE)." }

    $tables = @()
    foreach ($name in $counts.Keys) {
        $tables += [ordered]@{ name = $name; rows = $counts[$name] }
    }
    $manifest = [ordered]@{
        database       = $Database
        created_at     = (Get-Date).ToString("s")
        source_host    = $env:COMPUTERNAME
        server_version = $serverVersion
        dump_tool      = $dumpVersion
        charset        = $schemaCols[0]
        collation      = $schemaCols[1]
        dump_file      = "$baseName.sql"
        dump_sha256    = (Get-FileHash $sqlPath -Algorithm SHA256).Hash
        table_count    = $tables.Count
        tables         = $tables
    }
    Write-UmbraUtf8File $manifestPath ($manifest | ConvertTo-Json -Depth 5)

    Compress-Archive -Path $sqlPath, $manifestPath -DestinationPath $zipPath -Force
    Remove-Item $manifestPath -Force
    if (-not $KeepSql) {
        Remove-Item $sqlPath -Force
    }

    # Retenção: mantém os $Keep backups mais recentes deste banco.
    if ($Keep -gt 0) {
        Get-ChildItem $OutputDir -Filter "${Database}_*.zip" |
            Sort-Object Name -Descending | Select-Object -Skip $Keep |
            ForEach-Object {
                Remove-Item $_.FullName -Force
                $oldSql = [IO.Path]::ChangeExtension($_.FullName, ".sql")
                if (Test-Path $oldSql) { Remove-Item $oldSql -Force }
            }
    }

    $totalRows = 0
    foreach ($v in $counts.Values) { $totalRows += $v }
    $sizeMb = [Math]::Round((Get-Item $zipPath).Length / 1MB, 2)
    Write-Host ("[backup] OK: {0} ({1} MB, {2} tabelas, {3} linhas)" -f $zipPath, $sizeMb, $tables.Count, $totalRows)
}
finally {
    Remove-UmbraMySqlOptionFile $optFile
}
