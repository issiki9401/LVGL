@echo off
chcp 65001 >nul
setlocal

set "GIT_BASH="
if exist "C:\Program Files\Git\bin\bash.exe" (
    set "GIT_BASH=C:\Program Files\Git\bin\bash.exe"
) else if exist "C:\Program Files (x86)\Git\bin\bash.exe" (
    set "GIT_BASH=C:\Program Files (x86)\Git\bin\bash.exe"
) else (
    for /f "delims=" %%i in ('where bash 2^>nul') do (
        echo %%i | findstr /i "Git" >nul
        if not errorlevel 1 (
            set "GIT_BASH=%%i"
            goto :found_bash
        )
    )
)

:found_bash
if "%GIT_BASH%"=="" (
    echo [錯誤] 找不到 Git Bash（bash.exe），請確認已安裝 Git for Windows。
    pause
    exit /b 1
)

"%GIT_BASH%" "%~dp0run_nttuai_av_wsl.sh" %*
set "EXIT_CODE=%ERRORLEVEL%"
exit /b %EXIT_CODE%
