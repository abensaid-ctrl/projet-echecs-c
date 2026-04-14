@echo off
echo =======================================
echo Compilation du jeu d'echecs...
echo =======================================

gcc echecs.c -o JeuEchecs.exe

IF %ERRORLEVEL% EQU 0 (
    echo.
    echo Succes ! Le fichier 'JeuEchecs.exe' a ete cree.
    echo Vous pouvez envoyer ce fichier a vos amis, ils n'ont besoin que de ce fichier pour jouer.
    echo.
) ELSE (
    echo.
    echo Erreur lors de la compilation. Vérifiez que GCC est bien installé.
    echo.
)
pause