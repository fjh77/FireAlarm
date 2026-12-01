@echo off
chcp 65001 >nul
cd /d "%~dp0"

echo ============================================
echo  Storage Fire Guard  -^>  GitHub
echo ============================================
echo.

set REPO=https://github.com/fjh77/-.git

git rev-parse --git-dir >nul 2>&1
if errorlevel 1 (
    echo [1/4] git init
    git init -q
) else (
    echo [1/4] repo already initialized
)

echo [2/4] stage all files
git add -A
git -c user.name="fjh77" -c user.email="fjh77@users.noreply.github.com" commit -q -m "feat: storage fire guard open-source release" 2>nul

echo [3/4] remote + branch = main
git remote remove origin >nul 2>&1
git remote add origin %REPO%
git branch -M main

echo [4/4] push
git push -u origin main

echo.
if errorlevel 1 (
    echo PUSH FAILED.
    echo.
    echo  A^) Login window not finished? sign in, then run this file again.
    echo  B^) See "CRYPT_E_NO_REVOCATION_CHECK"? run:
    echo       git config --global http.schannelCheckRevoke false
    echo     then run this file again.
) else (
    echo DONE  -^>  %REPO%
)
echo.
pause
