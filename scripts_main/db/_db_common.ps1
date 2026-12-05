# _db_common.ps1 — funções comuns de backup/restauração do banco (dot-source; não rodar sozinho).
# A senha nunca vai para a linha de comando nem para log: fica num option file temporário apagado no fim.

Set-StrictMode -Version 2.0

function Get-UmbraRepoRoot {
    return (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
}

function Resolve-UmbraMySqlBin {
    param([string]$MySqlBin)

    $candidates = @()
    if ($MySqlBin) { $candidates += $MySqlBin }
    $candidates += Get-ChildItem "C:\Program Files\MySQL" -Directory -Filter "MySQL Server*" -ErrorAction SilentlyContinue |
        Sort-Object Name -Descending | ForEach-Object { Join-Path $_.FullName "bin" }
    $candidates += Get-ChildItem "C:\wamp64\bin\mysql" -Directory -ErrorAction SilentlyContinue |
        Sort-Object Name -Descending | ForEach-Object { Join-Path $_.FullName "bin" }

    foreach ($dir in $candidates) {
        if ((Test-Path (Join-Path $dir "mysqldump.exe")) -and (Test-Path (Join-Path $dir "mysql.exe"))) {
            return (Resolve-Path $dir).Path
        }
    }
    $onPath = Get-Command mysqldump.exe -ErrorAction SilentlyContinue
    if ($onPath) {
        return (Split-Path $onPath.Source -Parent)
    }
    throw "mysqldump.exe/mysql.exe não encontrados. Informe a pasta bin com -MySqlBin."
}

function Get-UmbraPlainPassword {
    param([string]$Password)

    if ($Password) { return $Password }
    if ($env:MYSQL_ROOT_PASSWORD) { return $env:MYSQL_ROOT_PASSWORD }
    $secure = Read-Host "Senha do MySQL" -AsSecureString
    $bstr = [Runtime.InteropServices.Marshal]::SecureStringToBSTR($secure)
    try {
        return [Runtime.InteropServices.Marshal]::PtrToStringBSTR($bstr)
    }
    finally {
        [Runtime.InteropServices.Marshal]::ZeroFreeBSTR($bstr)
    }
}

function New-UmbraMySqlOptionFile {
    param(
        [string]$DbHost,
        [int]$Port,
        [string]$User,
        [string]$Password
    )

    # Option file [client]: evita a senha na linha de comando (visível na lista de processos).
    $escaped = $Password.Replace('\', '\\').Replace('"', '\"')
    $path = Join-Path $env:TEMP ("umbra_mysql_{0}.cnf" -f [Guid]::NewGuid().ToString("N"))
    $lines = @(
        "[client]",
        "host=$DbHost",
        "port=$Port",
        "user=$User",
        "password=`"$escaped`""
    )
    [IO.File]::WriteAllLines($path, $lines, (New-Object Text.UTF8Encoding($false)))
    return $path
}

function Remove-UmbraMySqlOptionFile {
    param([string]$Path)

    if ($Path -and (Test-Path $Path)) {
        Remove-Item $Path -Force -ErrorAction SilentlyContinue
    }
}

function Invoke-UmbraMySqlQuery {
    param(
        [string]$MySqlExe,
        [string]$OptionFile,
        [string]$Sql,
        [string]$Database = ""
    )

    $cliArgs = @("--defaults-extra-file=$OptionFile", "--default-character-set=utf8mb4", "-N", "-B", "-e", $Sql)
    if ($Database) { $cliArgs += $Database }
    $out = & $MySqlExe @cliArgs
    if ($LASTEXITCODE -ne 0) {
        throw "Falha na consulta ao MySQL (código $LASTEXITCODE)."
    }
    # Vírgula: devolve sempre array (o PowerShell desmonta array de 1 item no return).
    if ($null -eq $out) { return ,@() }
    return ,@($out)
}

function Get-UmbraTableRowCounts {
    param(
        [string]$MySqlExe,
        [string]$OptionFile,
        [string]$Database
    )

    # Contagem exata (COUNT(*)), não a estimativa do information_schema.
    $tables = Invoke-UmbraMySqlQuery $MySqlExe $OptionFile ("SELECT table_name FROM information_schema.tables " +
        "WHERE table_schema='$Database' AND table_type='BASE TABLE' ORDER BY table_name")
    $result = [ordered]@{}
    $batchSize = 40
    for ($i = 0; $i -lt $tables.Count; $i += $batchSize) {
        $batch = $tables[$i..([Math]::Min($i + $batchSize, $tables.Count) - 1)]
        $parts = $batch | ForEach-Object { "SELECT '$_', COUNT(*) FROM ``$_``" }
        $rows = Invoke-UmbraMySqlQuery $MySqlExe $OptionFile ($parts -join " UNION ALL ") $Database
        foreach ($row in $rows) {
            $cols = $row -split "`t"
            $result[$cols[0]] = [int64]$cols[1]
        }
    }
    return $result
}

function Write-UmbraUtf8File {
    param([string]$Path, [string]$Content)

    [IO.File]::WriteAllText($Path, $Content, (New-Object Text.UTF8Encoding($false)))
}
