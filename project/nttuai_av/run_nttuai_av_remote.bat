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

if not "%~1"=="" goto :run_with_args
if not "%SSH_TARGET%"=="" goto :run_with_args

echo 請確認已開啟本機 XLaunch（VcXsrv，Display 設為 0 並勾選 Disable access control）。
set /p "SSH_INPUT=請輸入遠端 Linux SSH 主機（例如 user@192.168.1.100 或 ~/.ssh/config 別名）: "
if "%SSH_INPUT%"=="" (
    echo [錯誤] 未輸入遠端主機，已取消執行。
    pause
    exit /b 1
)

"%GIT_BASH%" "%~dp0run_nttuai_av_remote.sh" --ssh "%SSH_INPUT%"
set "EXIT_CODE=%ERRORLEVEL%"
if not "%EXIT_CODE%"=="0" pause
exit /b %EXIT_CODE%

:run_with_args
"%GIT_BASH%" "%~dp0run_nttuai_av_remote.sh" %*
set "EXIT_CODE=%ERRORLEVEL%"
exit /b %EXIT_CODE%
