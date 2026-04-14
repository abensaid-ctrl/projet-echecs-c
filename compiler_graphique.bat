@echo off
echo =======================================
echo Compilation Graphique du jeu d'echecs...
echo =======================================

gcc echecs_graphique.c -o JeuEchecs_Graphique.exe -lraylib -lgdi32 -lwinmm

IF %ERRORLEVEL% EQU 0 (
    echo.
    echo Succes ! Le jeu graphique 'JeuEchecs_Graphique.exe' a ete cree.
    echo Lancement du jeu...
    echo.
    start JeuEchecs_Graphique.exe
) ELSE (
    echo.
    echo Erreur lors de la compilation avec Raylib.
    echo.
)
pause