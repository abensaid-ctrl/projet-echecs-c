/*
 * ============================================================
 *  JEU D'ECHECS EN C - Terminal
 *  Auteur  : Projet de programmation
 *
 *  Compiler : gcc echecs.c -o echecs
 *  Lancer   : ./echecs          (Linux/Mac)
 *             echecs.exe        (Windows)
 *
 *  Format des coups : e2e4   (case depart + case arrivee)
 *  Promotion        : e7e8Q  (Q=Dame R=Tour B=Fou N=Cavalier)
 *  Commandes        : help   afficher l'aide
 *                     quit   quitter
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* ============================================================
   TYPES ET CONSTANTES
   ============================================================ */

/* Types de pieces */
#define VIDE     0
#define PION     1
#define CAVALIER 2
#define FOU      3
#define TOUR     4
#define DAME     5
#define ROI      6

/* Couleurs */
#define AUCUN  0
#define BLANC  1
#define NOIR   2

/* Une piece = type + couleur */
typedef struct {
    int type;
    int couleur;
} Piece;

/* Le plateau 8x8 et toutes les infos de la partie */
typedef struct {
    Piece cases[8][8];   /* [ligne][colonne]  ligne 0 = rangee 8 (noirs) */
    int   tour;          /* BLANC ou NOIR */
    int   roqueB_roi;    /* Blanc peut encore faire petit roque */
    int   roqueB_dame;   /* Blanc peut encore faire grand roque */
    int   roqueN_roi;    /* Noir peut encore faire petit roque  */
    int   roqueN_dame;   /* Noir peut encore faire grand roque  */
    int   ep_col;        /* Colonne de la prise en passant (-1 si aucune) */
    int   ep_ligne;      /* Ligne de la prise en passant */
} Plateau;

/* Un mouvement */
typedef struct {
    int l1, c1;   /* Case depart */
    int l2, c2;   /* Case arrivee */
    int promo;    /* Type de promotion (VIDE si pas de promotion) */
} Mouvement;

/* ============================================================
   AFFICHAGE
   ============================================================ */

/* Retourne le caractere representant une piece */
char symbole(Piece p) {
    if (p.type == VIDE) return '.';
    /* Majuscule = Blanc, minuscule = Noir */
    char c;
    switch(p.type) {
        case PION:     c = 'P'; break;
        case CAVALIER: c = 'C'; break;
        case FOU:      c = 'F'; break;
        case TOUR:     c = 'T'; break;
        case DAME:     c = 'D'; break;
        case ROI:      c = 'R'; break;
        default:       c = '.'; break;
    }
    return (p.couleur == BLANC) ? c : (char)tolower(c);
}

/* Affiche le plateau dans le terminal */
void afficherPlateau(const Plateau *pl) {
    printf("\n");
    printf("    a   b   c   d   e   f   g   h\n");
    printf("  +---+---+---+---+---+---+---+---+\n");

    for (int l = 0; l < 8; l++) {
        printf("%d |", 8 - l);
        for (int c = 0; c < 8; c++) {
            /* Cases claires/sombres avec un espace */
            char fond = ((l + c) % 2 == 0) ? ' ' : ':';
            char sym  = symbole(pl->cases[l][c]);
            if (sym == '.') sym = fond;
            printf(" %c%c|", sym, fond);
        }
        printf(" %d\n", 8 - l);
        printf("  +---+---+---+---+---+---+---+---+\n");
    }

    printf("    a   b   c   d   e   f   g   h\n\n");
    printf("  Majuscule=Blanc  minuscule=Noir\n");
    printf("  P=Pion  C=Cavalier  F=Fou  T=Tour  D=Dame  R=Roi\n\n");
}

/* ============================================================
   INITIALISATION
   ============================================================ */

void initPlateau(Plateau *pl) {
    /* Vider tout */
    memset(pl, 0, sizeof(Plateau));
    pl->tour       = BLANC;
    pl->roqueB_roi = pl->roqueB_dame = 1;
    pl->roqueN_roi = pl->roqueN_dame = 1;
    pl->ep_col     = -1;
    pl->ep_ligne   = -1;

    /* Rangee du fond */
    int back[] = {TOUR, CAVALIER, FOU, DAME, ROI, FOU, CAVALIER, TOUR};

    for (int c = 0; c < 8; c++) {
        pl->cases[0][c] = (Piece){back[c], NOIR};
        pl->cases[1][c] = (Piece){PION,    NOIR};
        pl->cases[6][c] = (Piece){PION,    BLANC};
        pl->cases[7][c] = (Piece){back[c], BLANC};
    }
}

/* ============================================================
   UTILITAIRES
   ============================================================ */

int inBounds(int l, int c) {
    return l >= 0 && l < 8 && c >= 0 && c < 8;
}

int adversaire(int couleur) {
    return (couleur == BLANC) ? NOIR : BLANC;
}

/* Trouve la position du roi d'une couleur */
int trouverRoi(const Plateau *pl, int couleur, int *rl, int *rc) {
    for (int l = 0; l < 8; l++)
        for (int c = 0; c < 8; c++)
            if (pl->cases[l][c].type == ROI && pl->cases[l][c].couleur == couleur) {
                *rl = l; *rc = c; return 1;
            }
    return 0;
}

/* ============================================================
   DETECTION DES CASES ATTAQUEES
   ============================================================ */

/*
 * Retourne 1 si la case (tl,tc) est attaquee par la couleur 'par'
 * sur le plateau 'pl'.
 */
int estAttaquee(const Plateau *pl, int tl, int tc, int par) {
    int dl, dc, adl, adc;

    for (int l = 0; l < 8; l++) {
        for (int c = 0; c < 8; c++) {
            Piece p = pl->cases[l][c];
            if (p.type == VIDE || p.couleur != par) continue;

            dl  = tl - l;
            dc  = tc - c;
            adl = abs(dl);
            adc = abs(dc);

            switch (p.type) {

                case PION: {
                    int dir = (par == BLANC) ? -1 : 1;
                    if (dl == dir && adc == 1) return 1;
                    break;
                }

                case CAVALIER:
                    if ((adl == 2 && adc == 1) || (adl == 1 && adc == 2)) return 1;
                    break;

                case ROI:
                    if (adl <= 1 && adc <= 1 && (adl + adc) > 0) return 1;
                    break;

                case FOU:
                case DAME:
                    /* Diagonales */
                    if (adl == adc && adl > 0) {
                        int sl = (dl > 0) ? 1 : -1;
                        int sc = (dc > 0) ? 1 : -1;
                        int bloque = 0;
                        for (int i = 1; i < adl; i++)
                            if (pl->cases[l + i*sl][c + i*sc].type != VIDE) { bloque = 1; break; }
                        if (!bloque) return 1;
                    }
                    if (p.type == FOU) break;
                    /* DAME continue avec les lignes/colonnes */
                    /* fall through */

                case TOUR:
                    /* Lignes et colonnes */
                    if (dl == 0 || dc == 0) {
                        int sl   = (dl == 0) ? 0 : (dl > 0 ? 1 : -1);
                        int sc   = (dc == 0) ? 0 : (dc > 0 ? 1 : -1);
                        int dist = (dl == 0) ? adc : adl;
                        int bloque = 0;
                        for (int i = 1; i < dist; i++)
                            if (pl->cases[l + i*sl][c + i*sc].type != VIDE) { bloque = 1; break; }
                        if (!bloque) return 1;
                    }
                    break;
            }
        }
    }
    return 0;
}

/* Retourne 1 si le roi de 'couleur' est en echec */
int enEchec(const Plateau *pl, int couleur) {
    int rl, rc;
    if (!trouverRoi(pl, couleur, &rl, &rc)) return 0;
    return estAttaquee(pl, rl, rc, adversaire(couleur));
}

/* ============================================================
   APPLICATION D'UN MOUVEMENT
   ============================================================ */

/*
 * Applique le mouvement sur une COPIE du plateau et retourne
 * la copie. Ne modifie pas le plateau original.
 */
Plateau appliquerMouvement(const Plateau *pl, Mouvement m) {
    Plateau np = *pl;
    Piece   p  = np.cases[m.l1][m.c1];
    int     cl = p.couleur;

    /* --- Prise en passant --- */
    if (p.type == PION && m.c2 == pl->ep_col && m.l2 == pl->ep_ligne) {
        /* Supprimer le pion adverse capture */
        int capLigne = (cl == BLANC) ? m.l2 + 1 : m.l2 - 1;
        np.cases[capLigne][m.c2] = (Piece){VIDE, AUCUN};
    }

    /* --- Roque --- */
    if (p.type == ROI && abs(m.c2 - m.c1) == 2) {
        int row = m.l1;
        if (m.c2 == 6) {
            /* Petit roque : deplacer la tour de h vers f */
            np.cases[row][5] = np.cases[row][7];
            np.cases[row][7] = (Piece){VIDE, AUCUN};
        } else {
            /* Grand roque : deplacer la tour de a vers d */
            np.cases[row][3] = np.cases[row][0];
            np.cases[row][0] = (Piece){VIDE, AUCUN};
        }
    }

    /* --- Deplacer la piece --- */
    np.cases[m.l2][m.c2] = p;
    np.cases[m.l1][m.c1] = (Piece){VIDE, AUCUN};

    /* --- Promotion --- */
    if (p.type == PION && (m.l2 == 0 || m.l2 == 7)) {
        int promo = (m.promo != VIDE) ? m.promo : DAME;
        np.cases[m.l2][m.c2] = (Piece){promo, cl};
    }

    /* --- Mise a jour en passant --- */
    np.ep_col   = -1;
    np.ep_ligne = -1;
    if (p.type == PION && abs(m.l2 - m.l1) == 2) {
        np.ep_col   = m.c1;
        np.ep_ligne = (m.l1 + m.l2) / 2;
    }

    /* --- Mise a jour droits au roque --- */
    if (p.type == ROI) {
        if (cl == BLANC) { np.roqueB_roi = 0; np.roqueB_dame = 0; }
        else             { np.roqueN_roi = 0; np.roqueN_dame = 0; }
    }
    if (p.type == TOUR) {
        if (cl == BLANC) {
            if (m.c1 == 7) np.roqueB_roi  = 0;
            if (m.c1 == 0) np.roqueB_dame = 0;
        } else {
            if (m.c1 == 7) np.roqueN_roi  = 0;
            if (m.c1 == 0) np.roqueN_dame = 0;
        }
    }

    /* Changer le tour */
    np.tour = adversaire(cl);
    return np;
}

/* ============================================================
   GENERATION DES MOUVEMENTS LEGAUX
   ============================================================ */

/*
 * Remplit 'buf' avec tous les mouvements legaux de la piece
 * en (l, c). Retourne le nombre de mouvements trouves.
 */
int mouvementsLegaux(const Plateau *pl, int l, int c, Mouvement *buf) {
    Piece p = pl->cases[l][c];
    if (p.type == VIDE || p.couleur != pl->tour) return 0;

    int   n   = 0;
    int   cl  = p.couleur;
    int   op  = adversaire(cl);

    /* Macro : tenter d'ajouter la case (nl,nc) si valide */
#define AJOUTER(NL, NC) \
    if (inBounds(NL, NC) && pl->cases[NL][NC].couleur != cl) { \
        Mouvement mv = {l, c, NL, NC, VIDE}; \
        Plateau np = appliquerMouvement(pl, mv); \
        if (!enEchec(&np, cl)) buf[n++] = mv; \
    }

    /* Macro : glisser dans une direction jusqu'a obstacle */
#define GLISSER(DL, DC) { \
    int nl = l+(DL), nc = c+(DC); \
    while (inBounds(nl, nc) && pl->cases[nl][nc].couleur != cl) { \
        Mouvement mv = {l, c, nl, nc, VIDE}; \
        Plateau np = appliquerMouvement(pl, mv); \
        if (!enEchec(&np, cl)) buf[n++] = mv; \
        if (pl->cases[nl][nc].type != VIDE) break; \
        nl += (DL); nc += (DC); \
    } \
}

    switch (p.type) {

        /* ---- PION ---- */
        case PION: {
            int dir   = (cl == BLANC) ? -1 : 1;
            int depart = (cl == BLANC) ?  6 : 1;

            /* Avancer d'une case */
            if (inBounds(l+dir, c) && pl->cases[l+dir][c].type == VIDE) {
                Mouvement mv = {l, c, l+dir, c, VIDE};
                Plateau np = appliquerMouvement(pl, mv);
                if (!enEchec(&np, cl)) buf[n++] = mv;

                /* Avancer de deux cases depuis la rangee de depart */
                if (l == depart && pl->cases[l+2*dir][c].type == VIDE) {
                    Mouvement mv2 = {l, c, l+2*dir, c, VIDE};
                    Plateau np2 = appliquerMouvement(pl, mv2);
                    if (!enEchec(&np2, cl)) buf[n++] = mv2;
                }
            }

            /* Captures diagonales */
            for (int dc = -1; dc <= 1; dc += 2) {
                if (!inBounds(l+dir, c+dc)) continue;
                Piece cible = pl->cases[l+dir][c+dc];
                /* Capture normale ou prise en passant */
                int epOk = (c+dc == pl->ep_col && l+dir == pl->ep_ligne);
                if ((cible.type != VIDE && cible.couleur != cl) || epOk) {
                    Mouvement mv = {l, c, l+dir, c+dc, VIDE};
                    Plateau np = appliquerMouvement(pl, mv);
                    if (!enEchec(&np, cl)) buf[n++] = mv;
                }
            }
            break;
        }

        /* ---- CAVALIER ---- */
        case CAVALIER: {
            int ds[8][2] = {{-2,-1},{-2,1},{-1,-2},{-1,2},{1,-2},{1,2},{2,-1},{2,1}};
            for (int i = 0; i < 8; i++) AJOUTER(l+ds[i][0], c+ds[i][1]);
            break;
        }

        /* ---- FOU ---- */
        case FOU:
            GLISSER(-1,-1) GLISSER(-1,1) GLISSER(1,-1) GLISSER(1,1)
            break;

        /* ---- TOUR ---- */
        case TOUR:
            GLISSER(-1,0) GLISSER(1,0) GLISSER(0,-1) GLISSER(0,1)
            break;

        /* ---- DAME ---- */
        case DAME:
            GLISSER(-1,-1) GLISSER(-1,1) GLISSER(1,-1) GLISSER(1,1)
            GLISSER(-1,0)  GLISSER(1,0)  GLISSER(0,-1) GLISSER(0,1)
            break;

        /* ---- ROI ---- */
        case ROI: {
            int ds[8][2] = {{-1,-1},{-1,0},{-1,1},{0,-1},{0,1},{1,-1},{1,0},{1,1}};
            for (int i = 0; i < 8; i++) AJOUTER(l+ds[i][0], c+ds[i][1]);

            /* --- Roque --- */
            int rangee = (cl == BLANC) ? 7 : 0;
            if (l == rangee && c == 4) {

                /* Petit roque (cote roi) */
                int canK = (cl == BLANC) ? pl->roqueB_roi : pl->roqueN_roi;
                if (canK &&
                    pl->cases[rangee][5].type == VIDE &&
                    pl->cases[rangee][6].type == VIDE &&
                    pl->cases[rangee][7].type == TOUR &&
                    pl->cases[rangee][7].couleur == cl &&
                    !estAttaquee(pl, rangee, 4, op) &&
                    !estAttaquee(pl, rangee, 5, op) &&
                    !estAttaquee(pl, rangee, 6, op)) {
                    Mouvement mv = {rangee, 4, rangee, 6, VIDE};
                    Plateau np = appliquerMouvement(pl, mv);
                    if (!enEchec(&np, cl)) buf[n++] = mv;
                }

                /* Grand roque (cote dame) */
                int canQ = (cl == BLANC) ? pl->roqueB_dame : pl->roqueN_dame;
                if (canQ &&
                    pl->cases[rangee][3].type == VIDE &&
                    pl->cases[rangee][2].type == VIDE &&
                    pl->cases[rangee][1].type == VIDE &&
                    pl->cases[rangee][0].type == TOUR &&
                    pl->cases[rangee][0].couleur == cl &&
                    !estAttaquee(pl, rangee, 4, op) &&
                    !estAttaquee(pl, rangee, 3, op) &&
                    !estAttaquee(pl, rangee, 2, op)) {
                    Mouvement mv = {rangee, 4, rangee, 2, VIDE};
                    Plateau np = appliquerMouvement(pl, mv);
                    if (!enEchec(&np, cl)) buf[n++] = mv;
                }
            }
            break;
        }
    }

#undef AJOUTER
#undef GLISSER

    return n;
}

/* Compte le total des mouvements legaux pour un camp */
int totalMouvements(const Plateau *pl, int couleur) {
    Mouvement buf[256];
    int total = 0;
    /* On doit forcer le tour pour tester les mouvements du camp */
    Plateau tmp = *pl;
    tmp.tour = couleur;
    for (int l = 0; l < 8; l++)
        for (int c = 0; c < 8; c++)
            if (tmp.cases[l][c].couleur == couleur)
                total += mouvementsLegaux(&tmp, l, c, buf);
    return total;
}

/* ============================================================
   CONVERSION DES COORDONNEES
   ============================================================ */

/* 'a'-'h' -> 0-7 */
int colChar(char ch) { return tolower(ch) - 'a'; }

/* '1'-'8' -> ligne 0-7  (rangee 8 = ligne 0) */
int ligneChar(char ch) { return 8 - (ch - '0'); }

/* Colonne 0-7 -> 'a'-'h' */
char colNom(int c) { return 'a' + c; }

/* Ligne 0-7 -> '1'-'8' */
char ligneNom(int l) { return '0' + (8 - l); }

/* ============================================================
   AFFICHAGE DU COUP
   ============================================================ */

void afficherCoup(Mouvement m, Piece piece, int estCapture, int estEchec, int estMat) {
    char notation[16] = {0};
    int  idx = 0;

    if (piece.type == ROI && abs(m.c2 - m.c1) == 2) {
        /* Roque */
        if (m.c2 == 6) strcpy(notation, "O-O");
        else            strcpy(notation, "O-O-O");
    } else {
        /* Piece */
        switch (piece.type) {
            case CAVALIER: notation[idx++] = 'C'; break;
            case FOU:      notation[idx++] = 'F'; break;
            case TOUR:     notation[idx++] = 'T'; break;
            case DAME:     notation[idx++] = 'D'; break;
            case ROI:      notation[idx++] = 'R'; break;
            default: break;  /* Pion : pas de lettre */
        }
        notation[idx++] = colNom(m.c1);
        notation[idx++] = ligneNom(m.l1);
        notation[idx++] = estCapture ? 'x' : '-';
        notation[idx++] = colNom(m.c2);
        notation[idx++] = ligneNom(m.l2);
        if (m.promo != VIDE) {
            notation[idx++] = '=';
            switch (m.promo) {
                case DAME:     notation[idx++] = 'D'; break;
                case TOUR:     notation[idx++] = 'T'; break;
                case FOU:      notation[idx++] = 'F'; break;
                case CAVALIER: notation[idx++] = 'C'; break;
            }
        }
    }
    if (estMat)   notation[idx++] = '#';
    else if (estEchec) notation[idx++] = '+';
    notation[idx] = '\0';

    printf("  >> Coup joue : %s\n", notation);
}

/* ============================================================
   AFFICHAGE DE L'AIDE
   ============================================================ */

void afficherAide(void) {
    printf("\n=== AIDE ===\n");
    printf("  Format des coups : [depart][arrivee]\n");
    printf("  Exemple  : e2e4   (pion de e2 vers e4)\n");
    printf("             g1f3   (cavalier de g1 vers f3)\n");
    printf("             e7e8D  (pion promu en Dame)\n");
    printf("\n  Lettres de promotion : D=Dame T=Tour F=Fou C=Cavalier\n");
    printf("\n  Commandes :\n");
    printf("    help  : afficher cette aide\n");
    printf("    quit  : quitter le jeu\n");
    printf("    new   : nouvelle partie\n");
    printf("\n  Pieces : P=Pion C=Cavalier F=Fou T=Tour D=Dame R=Roi\n");
    printf("  Majuscule=Blanc  minuscule=Noir\n\n");
}

/* ============================================================
   DEMANDER LA PROMOTION
   ============================================================ */

int demanderPromotion(void) {
    char input[16];
    printf("  Promotion ! Choisir : D=Dame  T=Tour  F=Fou  C=Cavalier\n");
    printf("  Votre choix : ");
    fflush(stdout);

    while (1) {
        if (!fgets(input, sizeof(input), stdin)) return DAME;
        char ch = toupper(input[0]);
        if (ch == 'D') return DAME;
        if (ch == 'T') return TOUR;
        if (ch == 'F') return FOU;
        if (ch == 'C') return CAVALIER;
        printf("  Choix invalide. D / T / F / C : ");
        fflush(stdout);
    }
}

/* ============================================================
   BOUCLE PRINCIPALE
   ============================================================ */

int main(void) {
    Plateau plateau;
    initPlateau(&plateau);

    printf("\n");
    printf("  +--------------------------------------------------------+\n");
    printf("  |                                                        |\n");
    printf("  |       _()_          JEU D'ECHECS EN C          _()_    |\n");
    printf("  |     /____ \\         -----------------        /____ \\   |\n");
    printf("  |    |      |                                 |      |   |\n");
    printf("  |    \\______/           Mode Terminal         \\______/   |\n");
    printf("  |                                                        |\n");
    printf("  +--------------------------------------------------------+\n\n");
    
    int mode = 0;
    printf("                   === MENU PRINCIPAL ===\n\n");
    printf("                [1] Joueur vs Joueur (Local)\n");
    printf("                [2] Joueur vs Ordinateur (IA)\n");
    printf("                [3] Quitter le jeu\n\n");
    printf("  +--------------------------------------------------------+\n");
    printf("  => Votre choix (1-3) : ");
    
    char entreeMode[10];
    if (fgets(entreeMode, sizeof(entreeMode), stdin)) {
        mode = atoi(entreeMode);
    }

    if (mode == 3) {
        printf("Au revoir !\n");
        return 0;
    }

    if (mode != 1 && mode != 2) {
        printf("Choix invalide, mode Joueur vs Joueur selectionne par defaut.\n");
        mode = 1;
    }

    /* Optionnel: Si mode == 2, on pourrait demander si le joueur veut jouer les Blancs ou les Noirs */

    printf("\n  Tapez 'help' pour l'aide, 'quit' pour quitter\n\n");

    afficherPlateau(&plateau);

    char input[32];

    while (1) {
        /* Afficher a qui c'est le tour */
        const char *couleurNom = (plateau.tour == BLANC) ? "BLANCS" : "NOIRS";
        printf("  [%s] Votre coup : ", couleurNom);
        fflush(stdout);

        /* Lire l'entree */
        if (!fgets(input, sizeof(input), stdin)) break;
        input[strcspn(input, "\n\r")] = '\0';  /* Supprimer newline */

        /* Commandes speciales */
        if (strcmp(input, "quit") == 0 || strcmp(input, "exit") == 0) {
            printf("  Au revoir !\n");
            break;
        }
        if (strcmp(input, "help") == 0) {
            afficherAide();
            continue;
        }
        if (strcmp(input, "new") == 0) {
            initPlateau(&plateau);
            printf("\n  Nouvelle partie !\n\n");
            afficherPlateau(&plateau);
            continue;
        }

        /* Verifier longueur minimale */
        if (strlen(input) < 4) {
            printf("  Format invalide. Exemple : e2e4\n");
            continue;
        }

        /* Decoder le coup */
        char c1ch = tolower(input[0]);
        char r1ch = input[1];
        char c2ch = tolower(input[2]);
        char r2ch = input[3];

        if (c1ch < 'a' || c1ch > 'h' || c2ch < 'a' || c2ch > 'h' ||
            r1ch < '1' || r1ch > '8' || r2ch < '1' || r2ch > '8') {
            printf("  Coordonnees invalides. Colonnes a-h, lignes 1-8.\n");
            continue;
        }

        int col1 = colChar(c1ch), lig1 = ligneChar(r1ch);
        int col2 = colChar(c2ch), lig2 = ligneChar(r2ch);

        /* Piece de promotion (si specifiee) */
        int promo = VIDE;
        if (strlen(input) >= 5) {
            char pc = toupper(input[4]);
            if      (pc == 'D') promo = DAME;
            else if (pc == 'T') promo = TOUR;
            else if (pc == 'F') promo = FOU;
            else if (pc == 'C') promo = CAVALIER;
        }

        /* Verifier qu'il y a une piece a deplacer */
        Piece piece = plateau.cases[lig1][col1];
        if (piece.type == VIDE) {
            printf("  Aucune piece en %c%c.\n", c1ch, r1ch);
            continue;
        }
        if (piece.couleur != plateau.tour) {
            printf("  Ce n'est pas votre piece.\n");
            continue;
        }

        /* Generer les mouvements legaux de cette piece */
        Mouvement buf[256];
        int n = mouvementsLegaux(&plateau, lig1, col1, buf);

        /* Chercher si le coup demande est dans la liste */
        int trouve = -1;
        for (int i = 0; i < n; i++) {
            if (buf[i].l2 == lig2 && buf[i].c2 == col2) {
                trouve = i; break;
            }
        }

        if (trouve == -1) {
            printf("  Coup illegal !\n");
            continue;
        }

        /* Appliquer le coup */
        Mouvement mv = buf[trouve];

        /* Demander la promotion si necessaire et pas encore specifiee */
        if (piece.type == PION && (lig2 == 0 || lig2 == 7)) {
            if (promo == VIDE) promo = demanderPromotion();
            mv.promo = promo;
        }

        int estCapture = (plateau.cases[lig2][col2].type != VIDE);
        plateau = appliquerMouvement(&plateau, mv);

        /* Verifier fin de partie */
        int suivant  = plateau.tour;
        int echec    = enEchec(&plateau, suivant);
        int nbMouvs  = totalMouvements(&plateau, suivant);
        int mat      = (nbMouvs == 0 && echec);
        int pat      = (nbMouvs == 0 && !echec);

        /* Afficher le coup joue */
        afficherCoup(mv, piece, estCapture, echec || mat, mat);

        /* Afficher le plateau */
        afficherPlateau(&plateau);

        /* Messages de fin */
        if (mat) {
            const char *gagnant = (suivant == BLANC) ? "NOIRS" : "BLANCS";
            printf("\n  *** ECHEC ET MAT ! Les %s gagnent ! ***\n\n", gagnant);
            printf("  Tapez 'new' pour rejouer ou 'quit' pour quitter.\n");
            /* Attendre une commande */
            while (1) {
                printf("  > ");
                fflush(stdout);
                if (!fgets(input, sizeof(input), stdin)) break;
                input[strcspn(input, "\n\r")] = '\0';
                if (strcmp(input,"quit")==0||strcmp(input,"exit")==0){printf("  Au revoir !\n"); return 0;}
                if (strcmp(input,"new")==0){initPlateau(&plateau);printf("\n  Nouvelle partie !\n\n");afficherPlateau(&plateau);break;}
            }
        } else if (pat) {
            printf("\n  *** PAT - Match nul ! ***\n\n");
            printf("  Tapez 'new' pour rejouer ou 'quit' pour quitter.\n");
            while (1) {
                printf("  > ");
                fflush(stdout);
                if (!fgets(input, sizeof(input), stdin)) break;
                input[strcspn(input, "\n\r")] = '\0';
                if (strcmp(input,"quit")==0||strcmp(input,"exit")==0){printf("  Au revoir !\n"); return 0;}
                if (strcmp(input,"new")==0){initPlateau(&plateau);printf("\n  Nouvelle partie !\n\n");afficherPlateau(&plateau);break;}
            }
        } else if (echec) {
            printf("  *** ECHEC ! ***\n");
        }
    }

    return 0;
}