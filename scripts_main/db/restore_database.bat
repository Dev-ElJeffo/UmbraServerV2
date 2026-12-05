@echo off
rem Restaura um backup: arraste o .zip para este arquivo ou rode: restore_database.bat backups\db\umbra_eternum_AAAA-MM-DD_HHMM.zip
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0restore_database.ps1" %*
pause
