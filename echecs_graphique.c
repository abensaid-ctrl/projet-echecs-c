#include "raylib.h"
#include <stdbool.h>
#include <stdlib.h>
#include <stdio.h>
#include <limits.h>
#include <string.h>
#include <time.h>
#include <math.h>

#define TAILLE_CASE 80
#define LARGEUR_PLATEAU (8 * TAILLE_CASE)
#define LARGEUR_PANNEAU 240
#define LARGEUR_ECRAN (LARGEUR_PLATEAU + LARGEUR_PANNEAU)
#define HAUTEUR_ECRAN (8 * TAILLE_CASE)

#define VIDE     0
#define PION     1
#define CAVALIER 2
#define FOU      3
#define TOUR     4
#define DAME     5
#define ROI      6

#define BLANC  1
#define NOIR   2

#define MENU_PRINCIPAL 0
#define MENU_DIFFICULTE 1
#define MENU_RANKED 2
#define MENU_HISTORIQUE 3
#define MENU_OPTIONS 4
#define JEU  5
#define FIN_JEU 6

#define PROFILE_FILE "profil_stats.dat"
#define HISTORY_FILE "historique_parties.txt"

typedef struct {
    int type;
    int couleur;
} Piece;

typedef struct {
    int l1, c1, l2, c2;
    int piecePrise;
    int typePrise;
    bool promotion;
} Move;

Piece cases[8][8];
int tourCourant = BLANC;
int etatJeu = MENU_PRINCIPAL;
int modeSelectionne = 0; // 0=JvJ, 1=JvIA
int difficulteSelectionnee = 0; // 0=Facile, 1=Moyen, 2=Difficile
int vainqueur = 0;

typedef struct {
    int parties;
    int victoires;
    int defaites;
    int nulles;
    int partiesClassees;
    int elo;
    int meilleurElo;
} ProfilJoueur;

ProfilJoueur profil = {0, 0, 0, 0, 0, 1200, 1200};

bool rankedActif = false;
int cadenceSelectionnee = 1; // 0=Blitz 3m, 1=Rapide 10m, 2=Classique 30m
float tempsBlanc = 0.0f;
float tempsNoir = 0.0f;
bool partieTermineeTraitee = false;
int dernierDeltaElo = 0;
int menuPrincipalSelection = 0;
int optionsSelection = 0;
bool afficherCoordonnees = true;
int themeSelectionne = 0;

char historique[200][160];
int nbHistorique = 0;

char coupsNotation[512][16];
int nbCoupsNotation = 0;

Piece mortesBlancs[32];
int nbMortsBlancs = 0;
Piece mortesNoirs[32];
int nbMortsNoirs = 0;

int lastMoveL1 = -1, lastMoveC1 = -1, lastMoveL2 = -1, lastMoveC2 = -1;

Color CASE_CLAIRE = { 238, 238, 210, 255 };
Color CASE_SOMBRE = { 118, 150, 86, 255 };
Color SURLIGNAGE = { 186, 202, 68, 200 };
Color SURLIGNAGE_DERNIER = { 255, 255, 51, 150 };
Color PANNEAU_FOND = { 38, 36, 33, 255 };
Color PANNEAU_CLAIRE = { 49, 46, 43, 255 };
Color TEXTE_CLAIR = { 200, 200, 200, 255 };

Texture2D texBlancs[7];
Texture2D texNoirs[7];

void chargerTextures() {
    texBlancs[PION] = LoadTexture("assets/wP.png");
    texBlancs[CAVALIER] = LoadTexture("assets/wN.png");
    texBlancs[FOU] = LoadTexture("assets/wB.png");
    texBlancs[TOUR] = LoadTexture("assets/wR.png");
    texBlancs[DAME] = LoadTexture("assets/wQ.png");
    texBlancs[ROI] = LoadTexture("assets/wK.png");
    texNoirs[PION] = LoadTexture("assets/bP.png");
    texNoirs[CAVALIER] = LoadTexture("assets/bN.png");
    texNoirs[FOU] = LoadTexture("assets/bB.png");
    texNoirs[TOUR] = LoadTexture("assets/bR.png");
    texNoirs[DAME] = LoadTexture("assets/bQ.png");
    texNoirs[ROI] = LoadTexture("assets/bK.png");
}

void dechargerTextures() {
    for(int i=1; i<=6; i++) { UnloadTexture(texBlancs[i]); UnloadTexture(texNoirs[i]); }
}

void initPlateau() {
    for (int l=0; l<8; l++) for (int c=0; c<8; c++) { cases[l][c].type = VIDE; cases[l][c].couleur = 0; }
    for (int c=0; c<8; c++) { cases[1][c].type = PION; cases[1][c].couleur = NOIR; cases[6][c].type = PION; cases[6][c].couleur = BLANC; }
    cases[0][0].type = cases[0][7].type = TOUR; cases[0][0].couleur = cases[0][7].couleur = NOIR;
    cases[7][0].type = cases[7][7].type = TOUR; cases[7][0].couleur = cases[7][7].couleur = BLANC;
    cases[0][1].type = cases[0][6].type = CAVALIER; cases[0][1].couleur = cases[0][6].couleur = NOIR;
    cases[7][1].type = cases[7][6].type = CAVALIER; cases[7][1].couleur = cases[7][6].couleur = BLANC;
    cases[0][2].type = cases[0][5].type = FOU; cases[0][2].couleur = cases[0][5].couleur = NOIR;
    cases[7][2].type = cases[7][5].type = FOU; cases[7][2].couleur = cases[7][5].couleur = BLANC;
    cases[0][3].type = DAME; cases[0][3].couleur = NOIR;
    cases[7][3].type = DAME; cases[7][3].couleur = BLANC;
    cases[0][4].type = ROI; cases[0][4].couleur = NOIR;
    cases[7][4].type = ROI; cases[7][4].couleur = BLANC;
    tourCourant = BLANC; nbMortsBlancs = 0; nbMortsNoirs = 0;
    lastMoveL1 = -1; lastMoveC1 = -1; lastMoveL2 = -1; lastMoveC2 = -1;
    vainqueur = 0;
}

void appliquerTheme(int idx) {
    if (idx == 0) {
        CASE_CLAIRE = (Color){238, 238, 210, 255};
        CASE_SOMBRE = (Color){118, 150, 86, 255};
        PANNEAU_FOND = (Color){38, 36, 33, 255};
        PANNEAU_CLAIRE = (Color){49, 46, 43, 255};
    } else if (idx == 1) {
        CASE_CLAIRE = (Color){235, 225, 210, 255};
        CASE_SOMBRE = (Color){140, 110, 90, 255};
        PANNEAU_FOND = (Color){25, 30, 42, 255};
        PANNEAU_CLAIRE = (Color){36, 43, 58, 255};
    } else {
        CASE_CLAIRE = (Color){223, 230, 242, 255};
        CASE_SOMBRE = (Color){77, 108, 152, 255};
        PANNEAU_FOND = (Color){20, 24, 30, 255};
        PANNEAU_CLAIRE = (Color){31, 37, 46, 255};
    }
}

void chargerProfil() {
    FILE* f = fopen(PROFILE_FILE, "r");
    if (!f) return;
    int lu = fscanf(f, "%d %d %d %d %d %d %d",
        &profil.parties,
        &profil.victoires,
        &profil.defaites,
        &profil.nulles,
        &profil.partiesClassees,
        &profil.elo,
        &profil.meilleurElo);
    fclose(f);
    if (lu != 7) {
        profil = (ProfilJoueur){0, 0, 0, 0, 0, 1200, 1200};
    }
}

void sauvegarderProfil() {
    FILE* f = fopen(PROFILE_FILE, "w");
    if (!f) return;
    fprintf(f, "%d %d %d %d %d %d %d\n",
        profil.parties,
        profil.victoires,
        profil.defaites,
        profil.nulles,
        profil.partiesClassees,
        profil.elo,
        profil.meilleurElo);
    fclose(f);
}

void chargerHistorique() {
    nbHistorique = 0;
    FILE* f = fopen(HISTORY_FILE, "r");
    if (!f) return;
    while (nbHistorique < 200 && fgets(historique[nbHistorique], sizeof(historique[nbHistorique]), f)) {
        size_t n = strlen(historique[nbHistorique]);
        if (n > 0 && historique[nbHistorique][n - 1] == '\n') historique[nbHistorique][n - 1] = '\0';
        nbHistorique++;
    }
    fclose(f);
}

void ajouterHistorique(const char* ligne) {
    FILE* f = fopen(HISTORY_FILE, "a");
    if (f) {
        fprintf(f, "%s\n", ligne);
        fclose(f);
    }
    chargerHistorique();
}

void formatHeure(char* out, int outSize) {
    time_t t = time(NULL);
    struct tm* tmInfo = localtime(&t);
    if (!tmInfo) {
        snprintf(out, outSize, "date inconnue");
        return;
    }
    strftime(out, outSize, "%Y-%m-%d %H:%M", tmInfo);
}

void ajouterNotationCoup(int l1, int c1, int l2, int c2) {
    if (nbCoupsNotation >= 512) return;
    char depCol = (char)('a' + c1);
    char depLig = (char)('8' - l1);
    char arrCol = (char)('a' + c2);
    char arrLig = (char)('8' - l2);
    snprintf(coupsNotation[nbCoupsNotation], sizeof(coupsNotation[nbCoupsNotation]), "%c%c%c%c", depCol, depLig, arrCol, arrLig);
    nbCoupsNotation++;
}

void demarrerPartie(bool ranked, int mode, int difficulte, int cadence) {
    rankedActif = ranked;
    modeSelectionne = mode;
    difficulteSelectionnee = difficulte;
    cadenceSelectionnee = cadence;
    nbCoupsNotation = 0;
    partieTermineeTraitee = false;
    dernierDeltaElo = 0;
    initPlateau();

    if (rankedActif) {
        if (cadenceSelectionnee == 0) {
            tempsBlanc = 180.0f;
            tempsNoir = 180.0f;
        } else if (cadenceSelectionnee == 1) {
            tempsBlanc = 600.0f;
            tempsNoir = 600.0f;
        } else {
            tempsBlanc = 1800.0f;
            tempsNoir = 1800.0f;
        }
    } else {
        tempsBlanc = 0.0f;
        tempsNoir = 0.0f;
    }
    etatJeu = JEU;
}

void traiterFinDePartie() {
    if (partieTermineeTraitee) return;
    partieTermineeTraitee = true;

    profil.parties++;
    if (vainqueur == BLANC) profil.victoires++;
    else if (vainqueur == NOIR) profil.defaites++;
    else profil.nulles++;

    if (rankedActif) {
        profil.partiesClassees++;
        int eloIA = (difficulteSelectionnee == 0) ? 1000 : (difficulteSelectionnee == 1 ? 1250 : 1500);
        double expected = 1.0 / (1.0 + pow(10.0, (double)(eloIA - profil.elo) / 400.0));
        double score = (vainqueur == BLANC) ? 1.0 : (vainqueur == NOIR ? 0.0 : 0.5);
        int delta = (int)round(24.0 * (score - expected));
        profil.elo += delta;
        if (profil.elo < 100) profil.elo = 100;
        if (profil.elo > profil.meilleurElo) profil.meilleurElo = profil.elo;
        dernierDeltaElo = delta;
    }

    char dateTxt[32];
    char ligne[160];
    formatHeure(dateTxt, sizeof(dateTxt));
    const char* resultat = (vainqueur == BLANC) ? "Victoire" : (vainqueur == NOIR ? "Defaite" : "Nulle");
    const char* modeTxt = rankedActif ? "Ranked" : (modeSelectionne == 0 ? "JvJ" : "JvIA");
    snprintf(ligne, sizeof(ligne), "%s | %s | %s | %d coups", dateTxt, modeTxt, resultat, nbCoupsNotation);
    ajouterHistorique(ligne);
    sauvegarderProfil();
}

bool estMouvementValide(int l1, int c1, int l2, int c2) {
    Piece p = cases[l1][c1];
    if (l1==l2 && c1==c2) return false;
    if (cases[l2][c2].type != VIDE && cases[l2][c2].couleur == p.couleur) return false;
    int dl = l2 - l1, dc = c2 - c1;
    int abs_dl = abs(dl), abs_dc = abs(dc);
    switch(p.type) {
        case PION: {
            int dir = (p.couleur == BLANC) ? -1 : 1;
            int depart = (p.couleur == BLANC) ? 6 : 1;
            if (dc==0 && dl==dir && cases[l2][c2].type==VIDE) return true;
            if (dc==0 && dl==2*dir && l1==depart && cases[l2][c2].type==VIDE && cases[l1+dir][c1].type==VIDE) return true;
            if (abs_dc==1 && dl==dir && cases[l2][c2].type!=VIDE) return true;
            return false;
        }
        case CAVALIER: return (abs_dl==2 && abs_dc==1) || (abs_dl==1 && abs_dc==2);
        case FOU:
            if (abs_dl == abs_dc) {
                int sL = dl>0?1:-1, sC = dc>0?1:-1;
                int l=l1+sL, c=c1+sC;
                while(l!=l2) { if(cases[l][c].type!=VIDE) return false; l+=sL; c+=sC; }
                return true;
            } return false;
        case TOUR:
            if (dl==0 || dc==0) {
                int sL = dl==0?0:(dl>0?1:-1), sC = dc==0?0:(dc>0?1:-1);
                int l=l1+sL, c=c1+sC;
                while(l!=l2 || c!=c2) { if(cases[l][c].type!=VIDE) return false; l+=sL; c+=sC; }
                return true;
            } return false;
        case DAME:
            if (abs_dl==abs_dc || dl==0 || dc==0) {
                int sL = dl==0?0:(dl>0?1:-1), sC = dc==0?0:(dc>0?1:-1);
                int l=l1+sL, c=c1+sC;
                while(l!=l2 || c!=c2) { if(cases[l][c].type!=VIDE) return false; l+=sL; c+=sC; }
                return true;
            } return false;
        case ROI: return (abs_dl<=1 && abs_dc<=1);
    }
    return false;
}

int getPieceValue(int type) {
    switch(type) {
        case PION: return 10;
        case CAVALIER: return 30;
        case FOU: return 30;
        case TOUR: return 50;
        case DAME: return 90;
        case ROI: return 9000;
        default: return 0;
    }
}

int evaluerPlateau() {
    int score = 0;
    for(int i=0; i<8; i++) for(int j=0; j<8; j++) {
        if(cases[i][j].type != VIDE) {
            int val = getPieceValue(cases[i][j].type);
            // On veut donner un petit bonus au centre de l'échiquier
            int centreBonus = 0;
            if(i>=3 && i<=4 && j>=3 && j<=4) centreBonus = 2;
            if(cases[i][j].couleur == NOIR) score += (val + centreBonus);
            else score -= (val + centreBonus);
        }
    }
    return score;
}

void genererMouvements(int couleur, Move* moves, int* count) {
    *count = 0;
    for(int l1=0; l1<8; l1++) {
        for(int c1=0; c1<8; c1++) {
            if(cases[l1][c1].type != VIDE && cases[l1][c1].couleur == couleur) {
                for(int l2=0; l2<8; l2++) {
                    for(int c2=0; c2<8; c2++) {
                        if(estMouvementValide(l1,c1,l2,c2)) {
                            moves[*count].l1 = l1; moves[*count].c1 = c1;
                            moves[*count].l2 = l2; moves[*count].c2 = c2;
                            moves[*count].piecePrise = cases[l2][c2].couleur;
                            moves[*count].typePrise = cases[l2][c2].type;
                            (*count)++;
                        }
                    }
                }
            }
        }
    }
}

void faireMouvement(Move m) {
    cases[m.l2][m.c2] = cases[m.l1][m.c1];
    cases[m.l1][m.c1].type = VIDE;
    cases[m.l1][m.c1].couleur = 0;
    // Promotion simple (sans interface)
    if(cases[m.l2][m.c2].type == PION && (m.l2 == 0 || m.l2 == 7)) cases[m.l2][m.c2].type = DAME;
}

void defaireMouvement(Move m) {
    cases[m.l1][m.c1] = cases[m.l2][m.c2];
    if(cases[m.l1][m.c1].type == DAME && (m.l1 == 1 || m.l1 == 6) && m.typePrise != DAME && m.typePrise != ROI) {
        // C'etait peut etre un pion promu (approximation pour l'IA)
        cases[m.l1][m.c1].type = PION;
    }
    cases[m.l2][m.c2].couleur = m.piecePrise;
    cases[m.l2][m.c2].type = m.typePrise;
}

// Minimax basique avec Alpha-Beta (IA joue NOIR, cherche max)
int minimax(int depth, int alpha, int beta, bool isMaximizing) {
    if(depth == 0) return evaluerPlateau();
    
    // Verif si roi mort (pour eviter des bugs de score)
    bool roiBlanc = false, roiNoir = false;
    for(int i=0;i<8;i++) for(int j=0;j<8;j++) {
        if(cases[i][j].type==ROI && cases[i][j].couleur==BLANC) roiBlanc=true;
        if(cases[i][j].type==ROI && cases[i][j].couleur==NOIR) roiNoir=true;
    }
    if(!roiBlanc) return 10000 + depth;
    if(!roiNoir) return -10000 - depth;

    Move moves[256];
    int numMoves = 0;
    genererMouvements(isMaximizing ? NOIR : BLANC, moves, &numMoves);
    if(numMoves == 0) return isMaximizing ? -10000 : 10000;

    if(isMaximizing) {
        int maxEval = -100000;
        for(int i=0; i<numMoves; i++) {
            faireMouvement(moves[i]);
            int eval = minimax(depth-1, alpha, beta, false);
            defaireMouvement(moves[i]);
            if(eval > maxEval) maxEval = eval;
            if(eval > alpha) alpha = eval;
            if(beta <= alpha) break;
        }
        return maxEval;
    } else {
        int minEval = 100000;
        for(int i=0; i<numMoves; i++) {
            faireMouvement(moves[i]);
            int eval = minimax(depth-1, alpha, beta, true);
            defaireMouvement(moves[i]);
            if(eval < minEval) minEval = eval;
            if(eval < beta) beta = eval;
            if(beta <= alpha) break;
        }
        return minEval;
    }
}

Move trouverMeilleurCoup(int prof) {
    Move moves[256];
    int numMoves = 0;
    genererMouvements(NOIR, moves, &numMoves);
    
    if (prof == 0) { // Facile : random
        return moves[GetRandomValue(0, numMoves - 1)];
    }

    Move bestMove = moves[0];
    int bestVal = -100000;
    
    for(int i=0; i<numMoves; i++) {
        faireMouvement(moves[i]);
        int moveVal = minimax(prof - 1, -100000, 100000, false);
        defaireMouvement(moves[i]);
        
        if(moveVal > bestVal) {
            bestVal = moveVal;
            bestMove = moves[i];
        }
    }
    return bestMove;
}

void DrawRectangleRoundedCustom(int x, int y, int width, int height, float roundness, Color color) {
    DrawRectangleRounded((Rectangle){x, y, width, height}, roundness, 16, color);
}

void drawPieceAbs(Piece p, int cx, int cy, float scale) {
    if (p.type == VIDE) return;
    Texture2D tex = (p.couleur == BLANC) ? texBlancs[p.type] : texNoirs[p.type];
    float w = tex.width * scale, h = tex.height * scale;
    DrawTextureEx(tex, (Vector2){cx - (int)(w/2.0f), cy - (int)(h/2.0f)}, 0.0f, scale, WHITE);
}

void drawPiece(Piece p, int x, int y) {
    if (p.type == VIDE) return;
    drawPieceAbs(p, x * TAILLE_CASE + TAILLE_CASE / 2, y * TAILLE_CASE + TAILLE_CASE / 2, 1.0f);
}

void drawBoutonCentre(Rectangle r, const char* txt, bool actif, bool hover) {
    Color fond = actif ? PANNEAU_CLAIRE : (Color){255, 255, 255, 12};
    if (hover && !actif) fond = (Color){255, 255, 255, 20};
    DrawRectangleRounded(r, 0.08f, 12, fond);
    if (actif || hover) DrawRectangleLinesEx(r, 2.0f, SURLIGNAGE);
    DrawText(txt, (int)(r.x + r.width/2 - MeasureText(txt, 24)/2), (int)(r.y + r.height/2 - 12), 24, actif ? SURLIGNAGE : TEXTE_CLAIR);
}

void formatTimer(float sec, char* out, int outSize) {
    if (sec < 0.0f) sec = 0.0f;
    int t = (int)sec;
    int m = t / 60;
    int s = t % 60;
    snprintf(out, outSize, "%02d:%02d", m, s);
}

int main(void) {
    InitWindow(LARGEUR_ECRAN, HAUTEUR_ECRAN, "Jeu d'Echecs - Ultime Edition");
    SetTargetFPS(60);
    chargerTextures();
    chargerProfil();
    chargerHistorique();
    appliquerTheme(themeSelectionne);
    initPlateau();

    int caseActiveX = -1;
    int caseActiveY = -1;

    while (!WindowShouldClose()) {
        if (etatJeu == MENU_PRINCIPAL) {
            const char* labels[6] = {
                "Jouer local (Joueur vs Joueur)",
                "Jouer vs Ordinateur",
                "Ranked local (Elo)",
                "Historique des parties",
                "Options",
                "Quitter"
            };
            Rectangle boutons[6];
            for (int i = 0; i < 6; i++) {
                boutons[i] = (Rectangle){LARGEUR_ECRAN/2.0f - 260.0f, 190.0f + i * 62.0f, 520.0f, 52.0f};
            }

            if (IsKeyPressed(KEY_UP)) menuPrincipalSelection = (menuPrincipalSelection + 5) % 6;
            if (IsKeyPressed(KEY_DOWN)) menuPrincipalSelection = (menuPrincipalSelection + 1) % 6;

            Vector2 mp = GetMousePosition();
            for (int i = 0; i < 6; i++) {
                if (CheckCollisionPointRec(mp, boutons[i])) {
                    menuPrincipalSelection = i;
                    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                        if (i == 0) demarrerPartie(false, 0, 0, 1);
                        else if (i == 1) etatJeu = MENU_DIFFICULTE;
                        else if (i == 2) etatJeu = MENU_RANKED;
                        else if (i == 3) etatJeu = MENU_HISTORIQUE;
                        else if (i == 4) etatJeu = MENU_OPTIONS;
                        else if (i == 5) break;
                    }
                }
            }

            if (IsKeyPressed(KEY_ENTER)) {
                if (menuPrincipalSelection == 0) demarrerPartie(false, 0, 0, 1);
                else if (menuPrincipalSelection == 1) etatJeu = MENU_DIFFICULTE;
                else if (menuPrincipalSelection == 2) etatJeu = MENU_RANKED;
                else if (menuPrincipalSelection == 3) etatJeu = MENU_HISTORIQUE;
                else if (menuPrincipalSelection == 4) etatJeu = MENU_OPTIONS;
                else if (menuPrincipalSelection == 5) break;
            }

            BeginDrawing();
            DrawRectangleGradientV(0, 0, LARGEUR_ECRAN, HAUTEUR_ECRAN, (Color){22, 22, 26, 255}, PANNEAU_FOND);
            DrawText("JEU D'ECHECS HD", LARGEUR_ECRAN/2 - MeasureText("JEU D'ECHECS HD", 56)/2, 58, 56, RAYWHITE);
            DrawText("ULTIME EDITION", LARGEUR_ECRAN/2 - MeasureText("ULTIME EDITION", 26)/2, 125, 26, SURLIGNAGE);

            DrawRectangleRounded((Rectangle){36, 36, 260, 112}, 0.12f, 12, Fade(PANNEAU_CLAIRE, 0.85f));
            DrawText(TextFormat("Elo: %d", profil.elo), 52, 54, 24, RAYWHITE);
            DrawText(TextFormat("Parties: %d", profil.parties), 52, 84, 18, TEXTE_CLAIR);
            DrawText(TextFormat("V:%d D:%d N:%d", profil.victoires, profil.defaites, profil.nulles), 52, 106, 18, TEXTE_CLAIR);

            for (int i = 0; i < 6; i++) {
                bool hover = CheckCollisionPointRec(mp, boutons[i]);
                drawBoutonCentre(boutons[i], labels[i], menuPrincipalSelection == i, hover);
            }

            DrawText("Navigation: HAUT/BAS + ENTREE ou SOURIS", LARGEUR_ECRAN/2 - MeasureText("Navigation: HAUT/BAS + ENTREE ou SOURIS", 18)/2, 585, 18, GRAY);
            EndDrawing();
        }
        else if (etatJeu == MENU_DIFFICULTE) {
            Vector2 mousePoint = GetMousePosition();
            Rectangle btnF = { (float)LARGEUR_ECRAN/2 - 180, 220, 360, 55 };
            Rectangle btnM = { (float)LARGEUR_ECRAN/2 - 180, 290, 360, 55 };
            Rectangle btnD = { (float)LARGEUR_ECRAN/2 - 180, 360, 360, 55 };

            if (CheckCollisionPointRec(mousePoint, btnF)) { difficulteSelectionnee = 0; if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) demarrerPartie(false, 1, 0, 1); }
            if (CheckCollisionPointRec(mousePoint, btnM)) { difficulteSelectionnee = 1; if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) demarrerPartie(false, 1, 1, 1); }
            if (CheckCollisionPointRec(mousePoint, btnD)) { difficulteSelectionnee = 2; if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) demarrerPartie(false, 1, 2, 1); }

            if (IsKeyPressed(KEY_UP)) difficulteSelectionnee = (difficulteSelectionnee - 1 + 3) % 3;
            if (IsKeyPressed(KEY_DOWN)) difficulteSelectionnee = (difficulteSelectionnee + 1) % 3;
            if (IsKeyPressed(KEY_ENTER)) demarrerPartie(false, 1, difficulteSelectionnee, 1);

            BeginDrawing();
            ClearBackground(PANNEAU_FOND);
            DrawText("CHOIX DE LA DIFFICULTE", LARGEUR_ECRAN/2 - MeasureText("CHOIX DE LA DIFFICULTE", 40)/2, 110, 40, WHITE);

            Color cF = (difficulteSelectionnee == 0) ? SURLIGNAGE : TEXTE_CLAIR;
            Color pF = (difficulteSelectionnee == 0) ? PANNEAU_CLAIRE : (Color){255, 255, 255, 10};
            DrawRectangleRec(btnF, pF);
            if(difficulteSelectionnee==0) DrawRectangleLinesEx(btnF, 2.0f, SURLIGNAGE);
            DrawText("Facile", LARGEUR_ECRAN/2-MeasureText("Facile",22)/2, btnF.y + 16, 22, cF);

            Color cM = (difficulteSelectionnee == 1) ? SURLIGNAGE : TEXTE_CLAIR;
            Color pM = (difficulteSelectionnee == 1) ? PANNEAU_CLAIRE : (Color){255, 255, 255, 10};
            DrawRectangleRec(btnM, pM);
            if(difficulteSelectionnee==1) DrawRectangleLinesEx(btnM, 2.0f, SURLIGNAGE);
            DrawText("Moyen", LARGEUR_ECRAN/2-MeasureText("Moyen",22)/2, btnM.y + 16, 22, cM);

            Color cD = (difficulteSelectionnee == 2) ? SURLIGNAGE : TEXTE_CLAIR;
            Color pD = (difficulteSelectionnee == 2) ? PANNEAU_CLAIRE : (Color){255, 255, 255, 10};
            DrawRectangleRec(btnD, pD);
            if(difficulteSelectionnee==2) DrawRectangleLinesEx(btnD, 2.0f, SURLIGNAGE);
            DrawText("Difficile", LARGEUR_ECRAN/2-MeasureText("Difficile",22)/2, btnD.y + 16, 22, cD);

            DrawText("ESC pour retourner", LARGEUR_ECRAN/2 - MeasureText("ESC pour retourner", 18)/2, 460, 18, GRAY);
            if (IsKeyPressed(KEY_ESCAPE)) etatJeu = MENU_PRINCIPAL;
            EndDrawing();
        }
        else if (etatJeu == MENU_RANKED) {
            Rectangle b1 = {LARGEUR_ECRAN/2.0f - 210, 230, 420, 55};
            Rectangle b2 = {LARGEUR_ECRAN/2.0f - 210, 300, 420, 55};
            Rectangle b3 = {LARGEUR_ECRAN/2.0f - 210, 370, 420, 55};
            Vector2 mp = GetMousePosition();

            if (IsKeyPressed(KEY_UP)) cadenceSelectionnee = (cadenceSelectionnee + 2) % 3;
            if (IsKeyPressed(KEY_DOWN)) cadenceSelectionnee = (cadenceSelectionnee + 1) % 3;
            if (IsKeyPressed(KEY_ENTER)) demarrerPartie(true, 1, 2, cadenceSelectionnee);

            if (CheckCollisionPointRec(mp, b1)) { cadenceSelectionnee = 0; if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) demarrerPartie(true, 1, 2, 0); }
            if (CheckCollisionPointRec(mp, b2)) { cadenceSelectionnee = 1; if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) demarrerPartie(true, 1, 2, 1); }
            if (CheckCollisionPointRec(mp, b3)) { cadenceSelectionnee = 2; if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) demarrerPartie(true, 1, 2, 2); }

            BeginDrawing();
            DrawRectangleGradientV(0, 0, LARGEUR_ECRAN, HAUTEUR_ECRAN, (Color){18, 21, 30, 255}, (Color){12, 14, 20, 255});
            DrawText("MODE RANKED LOCAL", LARGEUR_ECRAN/2 - MeasureText("MODE RANKED LOCAL", 48)/2, 90, 48, RAYWHITE);
            DrawText(TextFormat("Elo actuel: %d  |  Meilleur: %d", profil.elo, profil.meilleurElo), LARGEUR_ECRAN/2 - MeasureText(TextFormat("Elo actuel: %d  |  Meilleur: %d", profil.elo, profil.meilleurElo), 22)/2, 150, 22, SURLIGNAGE);
            drawBoutonCentre(b1, "BLITZ 3 min", cadenceSelectionnee == 0, CheckCollisionPointRec(mp, b1));
            drawBoutonCentre(b2, "RAPIDE 10 min", cadenceSelectionnee == 1, CheckCollisionPointRec(mp, b2));
            drawBoutonCentre(b3, "CLASSIQUE 30 min", cadenceSelectionnee == 2, CheckCollisionPointRec(mp, b3));
            DrawText("Ranked joue contre IA Difficile", LARGEUR_ECRAN/2 - MeasureText("Ranked joue contre IA Difficile", 20)/2, 465, 20, GRAY);
            DrawText("ENTREE ou CLIC pour lancer | ESC pour retour", LARGEUR_ECRAN/2 - MeasureText("ENTREE ou CLIC pour lancer | ESC pour retour", 18)/2, 505, 18, GRAY);
            if (IsKeyPressed(KEY_ESCAPE)) etatJeu = MENU_PRINCIPAL;
            EndDrawing();
        }
        else if (etatJeu == MENU_HISTORIQUE) {
            if (IsKeyPressed(KEY_ESCAPE) || IsMouseButtonPressed(MOUSE_RIGHT_BUTTON)) etatJeu = MENU_PRINCIPAL;
            BeginDrawing();
            ClearBackground(PANNEAU_FOND);
            DrawText("HISTORIQUE DES PARTIES", LARGEUR_ECRAN/2 - MeasureText("HISTORIQUE DES PARTIES", 42)/2, 50, 42, RAYWHITE);
            DrawText("ESC ou clic droit pour retour", LARGEUR_ECRAN/2 - MeasureText("ESC ou clic droit pour retour", 18)/2, 98, 18, GRAY);

            int start = (nbHistorique > 16) ? nbHistorique - 16 : 0;
            int y = 150;
            if (nbHistorique == 0) {
                DrawText("Aucune partie enregistree", LARGEUR_ECRAN/2 - MeasureText("Aucune partie enregistree", 24)/2, y, 24, LIGHTGRAY);
            } else {
                for (int i = start; i < nbHistorique; i++) {
                    DrawRectangleRounded((Rectangle){50, (float)y - 8, LARGEUR_ECRAN - 100.0f, 30.0f}, 0.08f, 8, (i % 2 == 0) ? Fade(PANNEAU_CLAIRE, 0.75f) : Fade(PANNEAU_CLAIRE, 0.45f));
                    DrawText(historique[i], 65, y, 18, TEXTE_CLAIR);
                    y += 34;
                }
            }
            EndDrawing();
        }
        else if (etatJeu == MENU_OPTIONS) {
            if (IsKeyPressed(KEY_UP)) optionsSelection = (optionsSelection + 2) % 3;
            if (IsKeyPressed(KEY_DOWN)) optionsSelection = (optionsSelection + 1) % 3;

            Rectangle optTheme = {LARGEUR_ECRAN/2.0f - 240, 220, 480, 56};
            Rectangle optCoord = {LARGEUR_ECRAN/2.0f - 240, 295, 480, 56};
            Rectangle optBack = {LARGEUR_ECRAN/2.0f - 240, 370, 480, 56};
            Vector2 mp = GetMousePosition();

            if ((optionsSelection == 0 && (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_RIGHT))) || (CheckCollisionPointRec(mp, optTheme) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON))) {
                themeSelectionne = (themeSelectionne + 1) % 3;
                appliquerTheme(themeSelectionne);
            }
            if ((optionsSelection == 1 && IsKeyPressed(KEY_ENTER)) || (CheckCollisionPointRec(mp, optCoord) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON))) {
                afficherCoordonnees = !afficherCoordonnees;
            }
            if ((optionsSelection == 2 && IsKeyPressed(KEY_ENTER)) || (CheckCollisionPointRec(mp, optBack) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) || IsKeyPressed(KEY_ESCAPE)) {
                etatJeu = MENU_PRINCIPAL;
            }

            BeginDrawing();
            ClearBackground(PANNEAU_FOND);
            DrawText("OPTIONS", LARGEUR_ECRAN/2 - MeasureText("OPTIONS", 50)/2, 95, 50, RAYWHITE);

            drawBoutonCentre(optTheme, TextFormat("Theme echiquier: %s", themeSelectionne == 0 ? "Classique" : (themeSelectionne == 1 ? "Noyer" : "Bleu acier")), optionsSelection == 0, CheckCollisionPointRec(mp, optTheme));
            drawBoutonCentre(optCoord, TextFormat("Afficher coordonnees: %s", afficherCoordonnees ? "Oui" : "Non"), optionsSelection == 1, CheckCollisionPointRec(mp, optCoord));
            drawBoutonCentre(optBack, "Retour menu principal", optionsSelection == 2, CheckCollisionPointRec(mp, optBack));

            DrawText("Entree/clic pour changer", LARGEUR_ECRAN/2 - MeasureText("Entree/clic pour changer", 18)/2, 460, 18, GRAY);
            EndDrawing();
        }
        else if (etatJeu == JEU || etatJeu == FIN_JEU) {
            if (etatJeu == FIN_JEU) {
                traiterFinDePartie();
                if (IsKeyPressed(KEY_ENTER)) { etatJeu = MENU_PRINCIPAL; }
            }
            else if (modeSelectionne == 1 && tourCourant == NOIR) {
                int prof = (difficulteSelectionnee == 0) ? 0 : (difficulteSelectionnee == 1 ? 2 : 4);
                Move m = trouverMeilleurCoup(prof);
                
                if (cases[m.l2][m.c2].type != VIDE) {
                    if(cases[m.l2][m.c2].type == ROI) { etatJeu = FIN_JEU; vainqueur = NOIR; }
                    mortesBlancs[nbMortsBlancs++] = cases[m.l2][m.c2];
                }
                cases[m.l2][m.c2] = cases[m.l1][m.c1];
                cases[m.l1][m.c1].type = VIDE;
                cases[m.l1][m.c1].couleur = 0;
                
                if(cases[m.l2][m.c2].type == PION && m.l2 == 7) cases[m.l2][m.c2].type = DAME; // Promotion
                
                lastMoveL1 = m.l1; lastMoveC1 = m.c1; lastMoveL2 = m.l2; lastMoveC2 = m.c2;
                ajouterNotationCoup(m.l1, m.c1, m.l2, m.c2);
                tourCourant = BLANC;
            } else {
                if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                    int mx = GetMouseX() / TAILLE_CASE, my = GetMouseY() / TAILLE_CASE;
                    if (mx < 8) {
                        if (caseActiveX == -1) { 
                            if (cases[my][mx].type != VIDE && cases[my][mx].couleur == tourCourant) {
                                caseActiveX = mx; caseActiveY = my;
                            }
                        } else { 
                            if (cases[my][mx].couleur == tourCourant) { caseActiveX = mx; caseActiveY = my; } 
                            else if (estMouvementValide(caseActiveY, caseActiveX, my, mx)) {
                                if (cases[my][mx].type != VIDE) {
                                    if(cases[my][mx].type == ROI) { etatJeu = FIN_JEU; vainqueur = tourCourant; }
                                    if (cases[my][mx].couleur == BLANC) mortesBlancs[nbMortsBlancs++] = cases[my][mx];
                                    else mortesNoirs[nbMortsNoirs++] = cases[my][mx];
                                }
                                cases[my][mx] = cases[caseActiveY][caseActiveX];
                                cases[caseActiveY][caseActiveX].type = VIDE;
                                cases[caseActiveY][caseActiveX].couleur = 0;
                                
                                if(cases[my][mx].type == PION && (my == 0 || my == 7)) cases[my][mx].type = DAME; // Promotion
                                
                                lastMoveL1 = caseActiveY; lastMoveC1 = caseActiveX; lastMoveL2 = my; lastMoveC2 = mx;
                                ajouterNotationCoup(caseActiveY, caseActiveX, my, mx);
                                caseActiveX = -1; caseActiveY = -1;
                                tourCourant = (tourCourant == BLANC) ? NOIR : BLANC;
                            }
                        }
                    }
                }
                if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) { caseActiveX = -1; caseActiveY = -1; }
            }

            BeginDrawing();
            ClearBackground(PANNEAU_FOND);

            if (rankedActif && etatJeu == JEU) {
                float dt = GetFrameTime();
                if (tourCourant == BLANC) tempsBlanc -= dt;
                else tempsNoir -= dt;
                if (tempsBlanc <= 0.0f) { vainqueur = NOIR; etatJeu = FIN_JEU; }
                if (tempsNoir <= 0.0f) { vainqueur = BLANC; etatJeu = FIN_JEU; }
            }

            for (int l = 0; l < 8; l++) {
                for (int c = 0; c < 8; c++) {
                    Color cc = ((l + c) % 2 == 0) ? CASE_CLAIRE : CASE_SOMBRE;
                    if ((l==lastMoveL1 && c==lastMoveC1) || (l==lastMoveL2 && c==lastMoveC2)) cc = SURLIGNAGE_DERNIER;
                    if (c == caseActiveX && l == caseActiveY) cc = SURLIGNAGE;
                    DrawRectangle(c * TAILLE_CASE, l * TAILLE_CASE, TAILLE_CASE, TAILLE_CASE, cc);
                    
                    if (afficherCoordonnees && l == 7) DrawText(TextFormat("%c", 'a'+c), c*TAILLE_CASE+65, l*TAILLE_CASE+60, 15, ((l+c)%2==0)?CASE_SOMBRE:CASE_CLAIRE);
                    if (afficherCoordonnees && c == 0) DrawText(TextFormat("%d", 8-l), c*TAILLE_CASE+5, l*TAILLE_CASE+5, 15, ((l+c)%2==0)?CASE_SOMBRE:CASE_CLAIRE);
                }
            }
            
            if (caseActiveX != -1 && caseActiveY != -1) {
                for (int l = 0; l < 8; l++) {
                    for (int c = 0; c < 8; c++) {
                        if (estMouvementValide(caseActiveY, caseActiveX, l, c)) {
                            int cx = c * TAILLE_CASE + TAILLE_CASE / 2, cy = l * TAILLE_CASE + TAILLE_CASE / 2;
                            if (cases[l][c].type != VIDE) {
                                DrawCircleLines(cx, cy, TAILLE_CASE/2 - 4, Fade(BLACK, 0.3f));
                            } else DrawCircle(cx, cy, 10, Fade(BLACK, 0.3f));
                        }
                    }
                }
            }
            
            for (int l=0; l<8; l++) for (int c=0; c<8; c++) drawPiece(cases[l][c], c, l);
            
            int panX = LARGEUR_PLATEAU, pad = 15;
            DrawRectangle(panX, 0, 5, HAUTEUR_ECRAN, (Color){30, 28, 25, 255});
            DrawRectangleRoundedCustom(panX+pad, pad, LARGEUR_PANNEAU-pad*2, 45, 0.5f, PANNEAU_CLAIRE);
            
            if (tourCourant == BLANC) {
                DrawCircle(panX+pad+22, pad+22, 10, RAYWHITE);
                DrawText("AU TOUR DES BLANCS", panX+pad+45, pad+17, 12, RAYWHITE);
            } else {
                DrawCircle(panX+pad+22, pad+22, 10, BLACK); DrawCircleLines(panX+pad+22, pad+22, 10, RAYWHITE);
                DrawText("AU TOUR DES NOIRS", panX+pad+45, pad+17, 12, LIGHTGRAY);
            }

            if (rankedActif) {
                char tb[16], tn[16];
                formatTimer(tempsBlanc, tb, sizeof(tb));
                formatTimer(tempsNoir, tn, sizeof(tn));
                DrawText(TextFormat("Ranked Elo: %d", profil.elo), panX+pad+10, pad+50, 16, SURLIGNAGE);
                DrawText(TextFormat("Blanc: %s", tb), panX+pad+10, pad+70, 16, RAYWHITE);
                DrawText(TextFormat("Noir : %s", tn), panX+pad+10, pad+90, 16, LIGHTGRAY);
            }
            
            DrawRectangleRoundedCustom(panX+pad, pad+60, LARGEUR_PANNEAU-pad*2, 160, 0.1f, PANNEAU_CLAIRE);
            DrawText("PRISONNIERS NOIRS", panX+pad+15, pad+75, 10, GRAY);
            for (int i=0; i<nbMortsNoirs; i++) drawPieceAbs(mortesNoirs[i], panX+pad+30+(i%5)*35, pad+105+(i/5)*35, 0.4f);

            DrawRectangleRoundedCustom(panX+pad, HAUTEUR_ECRAN-pad-160, LARGEUR_PANNEAU-pad*2, 160, 0.1f, PANNEAU_CLAIRE);
            DrawText("PRISONNIERS BLANCS", panX+pad+15, HAUTEUR_ECRAN-pad-145, 10, GRAY);
            for (int i=0; i<nbMortsBlancs; i++) drawPieceAbs(mortesBlancs[i], panX+pad+30+(i%5)*35, HAUTEUR_ECRAN-pad-110+(i/5)*35, 0.4f);

            DrawRectangleRoundedCustom(panX+pad, pad+230, LARGEUR_PANNEAU-pad*2, 230, 0.1f, PANNEAU_CLAIRE);
            DrawText("HISTORIQUE COUPS", panX+pad+15, pad+245, 12, GRAY);
            int startC = (nbCoupsNotation > 11) ? nbCoupsNotation - 11 : 0;
            int yC = pad + 265;
            for (int i = startC; i < nbCoupsNotation; i++) {
                DrawText(TextFormat("%2d. %s", i + 1, coupsNotation[i]), panX+pad+15, yC, 14, TEXTE_CLAIR);
                yC += 18;
            }

            if (etatJeu == FIN_JEU) {
                DrawRectangle(0, 0, LARGEUR_ECRAN, HAUTEUR_ECRAN, Fade(BLACK, 0.8f));
                DrawRectangleRoundedCustom(LARGEUR_ECRAN/2 - 200, HAUTEUR_ECRAN/2 - 100, 400, 200, 0.1f, PANNEAU_FOND);
                DrawRectangleLinesEx((Rectangle){LARGEUR_ECRAN/2 - 200, HAUTEUR_ECRAN/2 - 100, 400, 200}, 2, SURLIGNAGE);
                const char* txt = (vainqueur == BLANC) ? "LES BLANCS ONT GAGNE !" : "LES NOIRS ONT GAGNE !";
                DrawText(txt, LARGEUR_ECRAN/2 - MeasureText(txt, 25)/2, HAUTEUR_ECRAN/2 - 30, 25, WHITE);
                if (rankedActif) {
                    DrawText(TextFormat("Elo %s%d", (dernierDeltaElo >= 0 ? "+" : ""), dernierDeltaElo), LARGEUR_ECRAN/2 - MeasureText(TextFormat("Elo %s%d", (dernierDeltaElo >= 0 ? "+" : ""), dernierDeltaElo), 20)/2, HAUTEUR_ECRAN/2 + 5, 20, SURLIGNAGE);
                }
                DrawText("Appuyez sur ENTREE pour menu", LARGEUR_ECRAN/2 - MeasureText("Appuyez sur ENTREE pour menu", 15)/2, HAUTEUR_ECRAN/2 + 35, 15, GRAY);
            }

            EndDrawing();
        }
    }
    dechargerTextures();
    CloseWindow();
    return 0;
}
