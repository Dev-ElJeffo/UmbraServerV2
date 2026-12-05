@echo off
rem Backup completo do banco umbra_eternum (ver docs_main\GUIA_BACKUP_RESTAURACAO_BANCO_UE561.md).
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0backup_database.ps1" %*
pause
