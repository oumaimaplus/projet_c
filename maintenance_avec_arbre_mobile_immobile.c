#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

/* =========================================================
   STRUCTURE DATE
   ========================================================= */

typedef struct date
{
    int jour;
    int mois;
    int annee;
} date;


/* =========================================================
   STRUCTURE PILE
   ========================================================= */

typedef struct noeud noeud;
typedef noeud *pile;

struct noeud
{
    date val;
    pile suiv;
};


/* =========================================================
   STRUCTURE PROBLEME
   ========================================================= */

typedef struct probleme
{
    char type[256];
    int degree;
} probleme;


/* =========================================================
   STRUCTURE RAPPORT
   ========================================================= */

typedef struct rapport
{
    probleme probleme;
    pile dates;
} rapport;


/* =========================================================
   STRUCTURE MACHINE
   ========================================================= */

typedef struct machine
{
    long ID;
    char nom[256];
    char categorie[256];
    char etat[256];
    int mobile;              /* 1 = mobile, 0 = immobile */
    rapport rapport;
} machine;


/* =========================================================
   STRUCTURE TECHNICIEN
   ========================================================= */

typedef struct technicien
{
    int cin;
    char nom[256];
    char categorie[256];
    bool disponibilite;
    int nb_interventions;
} technicien;


/* =========================================================
   STRUCTURE MACHINE MAINTENUE
   ========================================================= */

typedef struct machine_maintenue
{
    machine M;
    char nom_technicien[256];
} machine_maintenue;

/* =========================================================
   ARBRE BINAIRE CHAINE
   Un arbre pour les machines immobiles et un arbre pour
   les machines mobiles.
   ========================================================= */

typedef struct noeud_arbre noeud_arbre;
typedef noeud_arbre *arbre;

struct noeud_arbre
{
    machine M;
    arbre gauche;
    arbre droit;
};


/* =========================================================
   STRUCTURE REPARATION
   Fichier reparation.txt : nom_machine|prix|date_fin
   ========================================================= */

typedef struct reparation
{
    char nom_machine[256];
    double prix;
    date date_fin;
    bool appliquee;
    char etat_reparation[50];
} reparation;


/* =========================================================
   STRUCTURE AFFECTATION MACHINE - TECHNICIEN
   Fichier affectations.txt : nom_machine|nom_technicien
   ========================================================= */

typedef struct affectation
{
    char nom_machine[256];
    char nom_technicien[256];
} affectation;


/* =========================================================
   HISTORIQUE
   ========================================================= */

void ajouter_historique(char nomFichier[], machine M, date D, double prix,
                        char nomTechnicien[], char ancienEtat[], char nouvelEtat[])
{
    FILE *f = fopen(nomFichier, "a");

    if (f == NULL)
    {
        printf("Erreur : impossible d'ouvrir %s\n", nomFichier);
        return;
    }

    fprintf(f, "%s|%02d/%02d/%04d|%.3f|%s|%s|%s|%s|%d\n",
            M.nom,
            D.jour, D.mois, D.annee,
            prix,
            nomTechnicien,
            ancienEtat,
            nouvelEtat,
            M.rapport.probleme.type,
            M.rapport.probleme.degree);

    fclose(f);
}


/* =========================================================
   STRUCTURE FILE
   ========================================================= */

typedef struct noeud_file noeud_file;
typedef noeud_file *file;

struct noeud_file
{
    machine *M;
    file suiv;
};


/* =========================================================
   STRUCTURE FILE MAINTENANCE
   ========================================================= */

typedef struct noeud_file_maintenance noeud_file_maintenance;
typedef noeud_file_maintenance *file_maintenance;

struct noeud_file_maintenance
{
    machine_maintenue MM;
    file_maintenance suiv;
};


/* =========================================================
   PILE VIDE
   ========================================================= */

void pile_vide(pile *P)
{
    *P = NULL;
}


/* =========================================================
   EMPILER
   ========================================================= */

void empiler(pile *P, date D)
{
    pile nouv;

    nouv = malloc(sizeof(noeud));

    if (nouv == NULL)
    {
        printf("Erreur allocation memoire.\n");
        exit(1);
    }

    nouv->val = D;
    nouv->suiv = *P;
    *P = nouv;
}


/* =========================================================
   LIBERER PILE
   ========================================================= */

void liberer_pile(pile *P)
{
    pile temp;

    while (*P != NULL)
    {
        temp = *P;
        *P = (*P)->suiv;
        free(temp);
    }
}


/* =========================================================
   COPIER PILE
   ========================================================= */

pile copier_pile(pile P)
{
    pile resultat = NULL;
    pile fin = NULL;
    pile nouv;

    while (P != NULL)
    {
        nouv = malloc(sizeof(noeud));

        if (nouv == NULL)
        {
            liberer_pile(&resultat);
            exit(1);
        }

        nouv->val = P->val;
        nouv->suiv = NULL;

        if (resultat == NULL)
        {
            resultat = nouv;
        }
        else
        {
            fin->suiv = nouv;
        }

        fin = nouv;
        P = P->suiv;
    }

    return resultat;
}


/* =========================================================
   CONVERTIR DATE
   ========================================================= */

date convertir_date(char chaine[])
{
    date D;

    D.jour = 0;
    D.mois = 0;
    D.annee = 0;

    sscanf(chaine, "%d/%d/%d",
           &D.jour,
           &D.mois,
           &D.annee);

    return D;
}


/* Charger plusieurs dates dans la pile en conservant leur ordre.
   Dans machines.txt, les dates sont separees par ; */
void charger_dates(pile *P, char chaine[])
{
    char *token;
    pile nouv;
    pile fin = NULL;
    date D;

    pile_vide(P);
    token = strtok(chaine, ";");

    while (token != NULL)
    {
        D = convertir_date(token);

        if (!(D.jour == 0 && D.mois == 0 && D.annee == 0))
        {
            nouv = malloc(sizeof(noeud));
            if (nouv == NULL)
            {
                liberer_pile(P);
                printf("Erreur allocation memoire dates.\n");
                exit(1);
            }

            nouv->val = D;
            nouv->suiv = NULL;

            if (*P == NULL)
                *P = nouv;
            else
                fin->suiv = nouv;

            fin = nouv;
        }

        token = strtok(NULL, ";");
    }
}


/* =========================================================
   LIRE MACHINES
   ========================================================= */

machine *lire_machines(char nomFichier[], int *N)
{
    FILE *f;
    machine *T = NULL;
    machine *temp;

    char ligne[1000];
    char *token;

    int capacite = 10;
    int i = 0;

    *N = 0;

    f = fopen(nomFichier, "r");

    if (f == NULL)
    {
        printf("Erreur : impossible d'ouvrir %s\n",
               nomFichier);
        return NULL;
    }

    T = malloc(capacite * sizeof(machine));

    if (T == NULL)
    {
        fclose(f);
        return NULL;
    }

    while (fgets(ligne, sizeof(ligne), f) != NULL)
    {
        if (strlen(ligne) <= 1)
            continue;

        if (i >= capacite)
        {
            capacite *= 2;

            temp = realloc(T, capacite * sizeof(machine));

            if (temp == NULL)
            {
                free(T);
                fclose(f);
                return NULL;
            }

            T = temp;
        }

        T[i].ID = 0;

        strcpy(T[i].nom, "");
        strcpy(T[i].categorie, "");
        strcpy(T[i].etat, "");
        strcpy(T[i].rapport.probleme.type, "");

        T[i].rapport.probleme.degree = 0;
        T[i].mobile = 0;

        pile_vide(&T[i].rapport.dates);

        ligne[strcspn(ligne, "\r\n")] = '\0';

        token = strtok(ligne, "|");

        if (token == NULL)
            continue;

        T[i].ID = atol(token);

        token = strtok(NULL, "|");

        if (token != NULL)
            strcpy(T[i].nom, token);

        token = strtok(NULL, "|");

        if (token != NULL)
            strcpy(T[i].categorie, token);

        token = strtok(NULL, "|");

        if (token != NULL)
            strcpy(T[i].etat, token);

        token = strtok(NULL, "|");

        if (token != NULL)
            strcpy(T[i].rapport.probleme.type, token);

        token = strtok(NULL, "|");

        if (token != NULL)
            T[i].rapport.probleme.degree = atoi(token);

        /* Lire d'abord le champ des dates et le champ mobile.
           Important : charger_dates utilise strtok(), donc on ne doit
           pas l'appeler avant d'avoir recupere le champ mobile. */
        char datesTexte[500];
        strcpy(datesTexte, "");

        token = strtok(NULL, "|");

        if (token != NULL)
            strcpy(datesTexte, token);

        /* Nouveau champ facultatif : 0 = immobile, 1 = mobile. */
        token = strtok(NULL, "|");

        if (token != NULL)
            T[i].mobile = atoi(token);

        if (datesTexte[0] != '\0')
            charger_dates(&T[i].rapport.dates, datesTexte);

        i++;
    }

    fclose(f);

    *N = i;

    return T;
}


/* =========================================================
   LIRE TECHNICIENS
   ========================================================= */

technicien *lire_techniciens(char nomFichier[], int *N)
{
    FILE *f;

    technicien *T = NULL;
    technicien *temp;

    technicien x;

    char ligne[1000];

    int capacite = 10;
    int i = 0;
    int disponible;

    *N = 0;

    f = fopen(nomFichier, "r");

    if (f == NULL)
    {
        printf("Erreur : impossible d'ouvrir %s\n",
               nomFichier);
        return NULL;
    }

    T = malloc(capacite * sizeof(technicien));

    if (T == NULL)
    {
        fclose(f);
        return NULL;
    }

    while (fgets(ligne, sizeof(ligne), f) != NULL)
    {
        ligne[strcspn(ligne, "\r\n")] = '\0';

        if (strlen(ligne) == 0)
            continue;

        if (sscanf(ligne,
                   "%d|%255[^|]|%255[^|]|%d",
                   &x.cin,
                   x.nom,
                   x.categorie,
                   &disponible) != 4)
        {
            continue;
        }

        if (i >= capacite)
        {
            capacite *= 2;

            temp = realloc(T, capacite * sizeof(technicien));

            if (temp == NULL)
            {
                free(T);
                fclose(f);
                return NULL;
            }

            T = temp;
        }

        x.disponibilite = (disponible != 0);
        x.nb_interventions = 0;

        T[i] = x;

        i++;
    }

    fclose(f);

    *N = i;

    return T;
}


/* =========================================================
   SAUVEGARDER TECHNICIENS
   ========================================================= */

void sauvegarder_techniciens(char nomFichier[],
                             technicien Ttech[],
                             int Ntech)
{
    FILE *f;
    int i;

    f = fopen(nomFichier, "w");

    if (f == NULL)
    {
        printf("Erreur sauvegarde techniciens.\n");
        return;
    }

    for (i = 0; i < Ntech; i++)
    {
        fprintf(f, "%d|%s|%s|%d\n",
                Ttech[i].cin,
                Ttech[i].nom,
                Ttech[i].categorie,
                Ttech[i].disponibilite ? 1 : 0);
    }

    fclose(f);
}


/* =========================================================
   CHERCHER CATEGORIE
   ========================================================= */

int chercher_categorie(char categories[][256],
                       int nbCategories,
                       char categorie[])
{
    int i;

    for (i = 0; i < nbCategories; i++)
    {
        if (strcmp(categories[i], categorie) == 0)
            return i;
    }

    return -1;
}


/* =========================================================
   CALCULER DIMENSIONS
   ========================================================= */

void calculer_dimensions(machine T[],
                         int N,
                         int *lignes,
                         int *colonnes,
                         char categories[][256])
{
    int compte[256];
    int nbCategories = 0;

    int i;
    int indice;

    *lignes = 0;

    for (i = 0; i < 256; i++)
        compte[i] = 0;

    for (i = 0; i < N; i++)
    {
        indice = chercher_categorie(
            categories,
            nbCategories,
            T[i].categorie
        );

        if (indice == -1)
        {
            strcpy(categories[nbCategories], T[i].categorie);

            indice = nbCategories;
            nbCategories++;
        }

        compte[indice]++;

        if (compte[indice] > *lignes)
            *lignes = compte[indice];
    }

    *colonnes = nbCategories;
}


/* =========================================================
   CREER MATRICE
   ========================================================= */

machine **creer_matrice(int lignes, int colonnes)
{
    machine **M;

    int i;
    int j;

    M = malloc(lignes * sizeof(machine *));

    if (M == NULL)
        return NULL;

    for (i = 0; i < lignes; i++)
    {
        M[i] = malloc(colonnes * sizeof(machine));

        if (M[i] == NULL)
        {
            for (j = 0; j < i; j++)
                free(M[j]);

            free(M);
            return NULL;
        }
    }

    for (i = 0; i < lignes; i++)
    {
        for (j = 0; j < colonnes; j++)
        {
            M[i][j].ID = 0;
            M[i][j].mobile = 0;

            strcpy(M[i][j].nom, "");
            strcpy(M[i][j].categorie, "");
            strcpy(M[i][j].etat, "");
            strcpy(M[i][j].rapport.probleme.type, "");

            M[i][j].rapport.probleme.degree = 0;

            pile_vide(&M[i][j].rapport.dates);
        }
    }

    return M;
}


/* =========================================================
   REMPLIR MATRICE
   ========================================================= */

void remplir_matrice(machine T[],
                     int N,
                     machine **M,
                     int lignes,
                     int colonnes,
                     char categories[][256])
{
    int position[256];

    int i;
    int j;
    int k;

    for (j = 0; j < colonnes; j++)
        position[j] = 0;

    for (i = 0; i < N; i++)
    {
        j = chercher_categorie(
            categories,
            colonnes,
            T[i].categorie
        );

        if (j != -1)
        {
            k = position[j];

            if (k < lignes)
            {
                M[k][j].ID = T[i].ID;
                M[k][j].mobile = T[i].mobile;

                strcpy(M[k][j].nom, T[i].nom);
                strcpy(M[k][j].categorie, T[i].categorie);
                strcpy(M[k][j].etat, T[i].etat);

                strcpy(M[k][j].rapport.probleme.type,
                       T[i].rapport.probleme.type);

                M[k][j].rapport.probleme.degree =
                    T[i].rapport.probleme.degree;

                M[k][j].rapport.dates =
                    copier_pile(T[i].rapport.dates);

                position[j]++;
            }
        }
    }
}


/* =========================================================
   AFFICHER DATES
   ========================================================= */

void afficher_dates(pile P)
{
    while (P != NULL)
    {
        printf("%02d/%02d/%04d",
               P->val.jour,
               P->val.mois,
               P->val.annee);

        if (P->suiv != NULL)
            printf(" -> ");

        P = P->suiv;
    }
}


/* =========================================================
   AFFICHER MACHINE
   ========================================================= */

void afficher_machine(machine M)
{
    printf("ID         : %ld\n", M.ID);
    printf("Nom        : %s\n", M.nom);
    printf("Categorie  : %s\n", M.categorie);
    printf("Etat       : %s\n", M.etat);
    printf("Mobilite   : %s\n", M.mobile ? "Mobile" : "Immobile");
    printf("Probleme   : %s\n", M.rapport.probleme.type);
    printf("Degree     : %d\n", M.rapport.probleme.degree);

    printf("Dates      : ");
    afficher_dates(M.rapport.dates);

    printf("\n");
}


/* =========================================================
   AFFICHER TABLEAU TECHNICIENS
   ========================================================= */

void afficher_tableau_techniciens(technicien T[], int N)
{
    int i;

    printf("\n");
    printf("============================================\n");
    printf("          TABLEAU DES TECHNICIENS\n");
    printf("============================================\n");

    if (N == 0)
        printf("\nAucun technicien trouve.\n");

    for (i = 0; i < N; i++)
    {
        printf("\nTECHNICIEN %d\n", i + 1);
        printf("--------------------------------------------\n");

        printf("CIN           : %d\n", T[i].cin);
        printf("Nom           : %s\n", T[i].nom);
        printf("Categorie     : %s\n", T[i].categorie);

        printf("Disponibilite : %s\n",
               T[i].disponibilite ? "Disponible" : "Non disponible");
    }

    printf("\n============================================\n");
}


/* =========================================================
   SAUVEGARDER MACHINES
   ========================================================= */

void sauvegarder_machines(char nomFichier[], machine T[], int N)
{
    FILE *f;
    int i;
    pile P;

    f = fopen(nomFichier, "w");

    if (f == NULL)
    {
        printf("Erreur sauvegarde machines.\n");
        return;
    }

    for (i = 0; i < N; i++)
    {
        fprintf(f, "%ld|%s|%s|%s|%s|%d|",
                T[i].ID,
                T[i].nom,
                T[i].categorie,
                T[i].etat,
                T[i].rapport.probleme.type,
                T[i].rapport.probleme.degree);

        P = T[i].rapport.dates;
        if (P == NULL)
            fprintf(f, "00/00/0000");
        else
        {
            while (P != NULL)
            {
                fprintf(f, "%02d/%02d/%04d",
                        P->val.jour,
                        P->val.mois,
                        P->val.annee);

                if (P->suiv != NULL)
                    fprintf(f, ";");

                P = P->suiv;
            }
        }

        fprintf(f, "|%d\n", T[i].mobile);
    }

    fclose(f);
}


/* =========================================================
   GESTION DU FICHIER DES AFFECTATIONS
   ========================================================= */

affectation *lire_affectations(char nomFichier[], int *Naff)
{
    FILE *f;
    affectation *A;
    affectation x;
    char ligne[600];
    int n = 0;

    *Naff = 0;
    A = malloc(500 * sizeof(affectation));
    if (A == NULL)
        return NULL;

    f = fopen(nomFichier, "r");
    if (f == NULL)
    {
        f = fopen(nomFichier, "w");
        if (f != NULL) fclose(f);
        return A;
    }

    while (fgets(ligne, sizeof(ligne), f) != NULL && n < 500)
    {
        ligne[strcspn(ligne, "\r\n")] = '\0';
        if (sscanf(ligne, "%255[^|]|%255[^|]",
                   x.nom_machine, x.nom_technicien) == 2)
            A[n++] = x;
    }

    fclose(f);
    *Naff = n;
    return A;
}

int chercher_affectation(affectation A[], int Naff, char nomMachine[])
{
    int i;
    for (i = 0; i < Naff; i++)
        if (strcmp(A[i].nom_machine, nomMachine) == 0)
            return i;
    return -1;
}

void ajouter_ou_modifier_affectation(affectation A[], int *Naff,
                                     char nomMachine[], char nomTechnicien[])
{
    int k = chercher_affectation(A, *Naff, nomMachine);
    if (k == -1)
    {
        if (*Naff >= 500) return;
        k = (*Naff)++;
    }
    strcpy(A[k].nom_machine, nomMachine);
    strcpy(A[k].nom_technicien, nomTechnicien);
}

void supprimer_affectation(affectation A[], int *Naff, char nomMachine[])
{
    int k = chercher_affectation(A, *Naff, nomMachine);
    int i;
    if (k == -1) return;
    for (i = k; i < *Naff - 1; i++)
        A[i] = A[i + 1];
    (*Naff)--;
}

void sauvegarder_affectations(char nomFichier[], affectation A[], int Naff)
{
    FILE *f = fopen(nomFichier, "w");
    int i;
    if (f == NULL)
    {
        printf("Erreur : impossible de sauvegarder %s\n", nomFichier);
        return;
    }
    for (i = 0; i < Naff; i++)
        fprintf(f, "%s|%s\n", A[i].nom_machine, A[i].nom_technicien);
    fclose(f);
}

int chercher_technicien_par_nom(technicien Ttech[], int Ntech, char nom[])
{
    int i;
    for (i = 0; i < Ntech; i++)
        if (strcmp(Ttech[i].nom, nom) == 0)
            return i;
    return -1;
}


/* =========================================================
   LIRE FICHIER DES REPARATIONS
   Format : nom_machine|prix|jj/mm/aaaa|reparee
   Etat possible : reparee ou non_reparee
   ========================================================= */

reparation *lire_reparations(char nomFichier[], int *Nrep)
{
    FILE *f;
    reparation *TR = NULL;
    reparation *temp;
    char ligne[1000];
    char dateTexte[100];
    int capacite = 10;
    int n = 0;

    *Nrep = 0;
    f = fopen(nomFichier, "r");

    if (f == NULL)
    {
        /* Creer le fichier s'il n'existe pas encore */
        f = fopen(nomFichier, "w");
        if (f != NULL)
            fclose(f);
        printf("Fichier %s cree. Ajoutez les reparations dedans.\n", nomFichier);
        return NULL;
    }

    TR = malloc(capacite * sizeof(reparation));
    if (TR == NULL)
    {
        fclose(f);
        return NULL;
    }

    while (fgets(ligne, sizeof(ligne), f) != NULL)
    {
        ligne[strcspn(ligne, "\r\n")] = '\0';
        if (ligne[0] == '\0')
            continue;

        if (n >= capacite)
        {
            capacite *= 2;
            temp = realloc(TR, capacite * sizeof(reparation));
            if (temp == NULL)
            {
                free(TR);
                fclose(f);
                return NULL;
            }
            TR = temp;
        }

        /*
           Nouveau format : nom_machine|prix|date_fin|etat_reparation
           Exemple : Machine_A1|180.500|29/11/2026|reparee

           Pour rester compatible avec l'ancien fichier,
           une ligne a 3 champs est consideree comme reparee.
        */
        {
            char etatTexte[50];
            int nbChamps;

            nbChamps = sscanf(ligne, "%255[^|]|%lf|%99[^|]|%49[^|]",
                              TR[n].nom_machine,
                              &TR[n].prix,
                              dateTexte,
                              etatTexte);

            if (nbChamps == 4 || nbChamps == 3)
            {
                TR[n].date_fin = convertir_date(dateTexte);

                if (nbChamps == 4)
                    strcpy(TR[n].etat_reparation, etatTexte);
                else
                    strcpy(TR[n].etat_reparation, "reparee");

                TR[n].appliquee = false;
                n++;
            }
        }
    }

    fclose(f);
    *Nrep = n;
    return TR;
}


/* Garder dans reparation.txt uniquement les reparations non appliquees. */
void sauvegarder_reparations_non_appliquees(char nomFichier[],
                                           reparation TR[], int Nrep)
{
    FILE *f = fopen(nomFichier, "w");
    int i;

    if (f == NULL)
    {
        printf("Erreur : impossible de sauvegarder %s\n", nomFichier);
        return;
    }

    for (i = 0; i < Nrep; i++)
    {
        if (!TR[i].appliquee)
        {
            fprintf(f, "%s|%.3f|%02d/%02d/%04d|%s\n",
                    TR[i].nom_machine,
                    TR[i].prix,
                    TR[i].date_fin.jour,
                    TR[i].date_fin.mois,
                    TR[i].date_fin.annee,
                    TR[i].etat_reparation);
        }
    }

    fclose(f);
}


/* =========================================================
   RECHERCHER UNE MACHINE DANS LA FILE MAINTENANCE
   ========================================================= */

noeud_file_maintenance *chercher_machine_maintenance(file_maintenance FM,
                                                      char nomMachine[])
{
    while (FM != NULL)
    {
        if (strcmp(FM->MM.M.nom, nomMachine) == 0)
            return FM;
        FM = FM->suiv;
    }
    return NULL;
}

void retirer_machine_maintenance(file_maintenance *FM, char nomMachine[])
{
    noeud_file_maintenance *P = *FM;
    noeud_file_maintenance *precedent = NULL;

    while (P != NULL)
    {
        if (strcmp(P->MM.M.nom, nomMachine) == 0)
        {
            if (precedent == NULL)
                *FM = P->suiv;
            else
                precedent->suiv = P->suiv;

            liberer_pile(&P->MM.M.rapport.dates);
            free(P);
            return;
        }
        precedent = P;
        P = P->suiv;
    }
}


/* =========================================================
   APPLIQUER LES REPARATIONS
   Si la machine est dans reparation.txt ET dans FM,
   elle passe a En marche.
   ========================================================= */

void appliquer_reparations(machine T[], int N,
                           file_maintenance *FMp,
                           reparation TR[], int Nrep,
                           technicien Ttech[], int Ntech,
                           affectation A[], int *Naff)
{
    file_maintenance FM;
    int i, j;
    int indiceMachine;
    noeud_file_maintenance *noeudTrouve;

    for (i = 0; i < Nrep; i++)
    {
        /* Une machine marquee non_reparee reste en maintenance. */
        if (strcmp(TR[i].etat_reparation, "reparee") != 0)
        {
            printf("\nMachine non reparee : %s\n", TR[i].nom_machine);
            printf("Elle reste dans la file de maintenance.\n");
            continue;
        }

        FM = *FMp;
        noeudTrouve = chercher_machine_maintenance(FM, TR[i].nom_machine);

        if (noeudTrouve == NULL)
        {
            printf("\nReparation ignoree : %s n'est pas dans la file maintenance.\n",
                   TR[i].nom_machine);
            continue;
        }

        indiceMachine = -1;
        for (j = 0; j < N; j++)
        {
            if (strcmp(T[j].nom, TR[i].nom_machine) == 0)
            {
                indiceMachine = j;
                break;
            }
        }

        if (indiceMachine == -1)
        {
            printf("\nErreur : machine %s introuvable dans le tableau.\n",
                   TR[i].nom_machine);
            continue;
        }

        /* Enregistrer la modification dans historique.txt. */
        ajouter_historique(
            "historique.txt",
            T[indiceMachine],
            TR[i].date_fin,
            TR[i].prix,
            noeudTrouve->MM.nom_technicien,
            "En maintenance",
            "En marche");

        /* La machine reparee passe a En marche dans le tableau principal. */
        strcpy(T[indiceMachine].etat, "En marche");

        /* La date de reparation devient le sommet de la pile. */
        empiler(&T[indiceMachine].rapport.dates, TR[i].date_fin);

        /* Synchroniser la machine dans la file de maintenance. */
        strcpy(noeudTrouve->MM.M.etat, "En marche");
        liberer_pile(&noeudTrouve->MM.M.rapport.dates);
        noeudTrouve->MM.M.rapport.dates =
            copier_pile(T[indiceMachine].rapport.dates);

        /* Le technicien redevient disponible apres la reparation. */
        if (strcmp(noeudTrouve->MM.nom_technicien,
                   "Aucun technicien disponible") != 0 &&
            strcmp(noeudTrouve->MM.nom_technicien,
                   "Technicien deja affecte") != 0)
        {
            for (j = 0; j < Ntech; j++)
            {
                if (strcmp(Ttech[j].nom,
                           noeudTrouve->MM.nom_technicien) == 0)
                {
                    Ttech[j].disponibilite = true;
                    Ttech[j].nb_interventions++;
                    break;
                }
            }
        }

        printf("\nREPARATION TERMINEE\n");
        printf("Machine : %s\n", TR[i].nom_machine);
        printf("Prix    : %.3f\n", TR[i].prix);
        printf("Date fin: %02d/%02d/%04d\n",
               TR[i].date_fin.jour,
               TR[i].date_fin.mois,
               TR[i].date_fin.annee);
        printf("Nouvel etat : %s\n", T[indiceMachine].etat);
        printf("Pile des dates apres reparation : ");
        afficher_dates(T[indiceMachine].rapport.dates);
        printf("\n");

        /* La machine n'est plus dans la file maintenance. */
        supprimer_affectation(A, Naff, TR[i].nom_machine);
        TR[i].appliquee = true;
        retirer_machine_maintenance(FMp, TR[i].nom_machine);
    }
}

/* =========================================================
   GESTION / AFFICHAGE DEMANDE
   Les machines en panne deviennent En maintenance
   ========================================================= */

void gestion_de_demande(machine T[], int N)
{
    int i;
    int numDemande = 0;

    printf("\n");
    printf("============================================\n");
    printf("             TABLEAU DEMANDE\n");
    printf("============================================\n");

    for (i = 0; i < N; i++)
    {
        if (strcmp(T[i].etat, "En panne") == 0)
        {
            numDemande++;

            printf("\nDEMANDE %d\n", numDemande);
            printf("--------------------------------------------\n");

            /* Afficher la machine avec son ancien etat */
            afficher_machine(T[i]);

            /* Changer son etat apres son ajout au tableau */
            strcpy(T[i].etat, "En maintenance");
        }
    }

    if (numDemande == 0)
        printf("\nAucune machine en panne.\n");

    printf("\n============================================\n");
}


/* =========================================================
   FILE VIDE
   ========================================================= */

void file_vide(file *F)
{
    *F = NULL;
}


/* =========================================================
   ENFILER SELON PRIORITE
   ========================================================= */

void enfiler_priorite(file *F, machine *M)
{
    noeud_file *Nouv;
    noeud_file *P;

    Nouv = malloc(sizeof(noeud_file));

    if (Nouv == NULL)
    {
        printf("Erreur allocation memoire.\n");
        exit(1);
    }

    Nouv->M = M;
    Nouv->suiv = NULL;

    if (*F == NULL)
    {
        *F = Nouv;
        return;
    }

    if (M->rapport.probleme.degree >
        (*F)->M->rapport.probleme.degree)
    {
        Nouv->suiv = *F;
        *F = Nouv;
        return;
    }

    P = *F;

    while (P->suiv != NULL &&
           P->suiv->M->rapport.probleme.degree >=
           M->rapport.probleme.degree)
    {
        P = P->suiv;
    }

    Nouv->suiv = P->suiv;
    P->suiv = Nouv;
}


/* =========================================================
   CONSTRUIRE FILE DES DEMANDES
   ========================================================= */

void construire_file_demandes(machine T[],
                              int N,
                              file *F)
{
    int i;

    file_vide(F);

    for (i = 0; i < N; i++)
    {
        if (strcmp(T[i].etat, "En panne") == 0)
            enfiler_priorite(F, &T[i]);
    }
}


/* =========================================================
   AFFICHER FILE
   ========================================================= */

void afficher_file(file F)
{
    int num = 1;

    printf("\n");
    printf("============================================\n");
    printf("             FILE DES DEMANDES\n");
    printf("        ORDRE DE PRIORITE DECROISSANT\n");
    printf("============================================\n");

    if (F == NULL)
        printf("\nAucune demande.\n");

    while (F != NULL)
    {
        printf("\nDEMANDE %d\n", num);
        printf("--------------------------------------------\n");

        afficher_machine(*(F->M));

        F = F->suiv;
        num++;
    }

    printf("\n============================================\n");
}


/* =========================================================
   LIBERER FILE
   ========================================================= */

void liberer_file(file *F)
{
    noeud_file *temp;

    while (*F != NULL)
    {
        temp = *F;
        *F = (*F)->suiv;
        free(temp);
    }
}


/* =========================================================
   AFFECTER TECHNICIEN
   ========================================================= */

int affecter_technicien(machine M,
                        technicien Ttech[],
                        int Ntech)
{
    int i;

    for (i = 0; i < Ntech; i++)
    {
        if (strcmp(Ttech[i].categorie, M.categorie) == 0 &&
            Ttech[i].disponibilite == true)
        {
            Ttech[i].disponibilite = false;

            return i;
        }
    }

    return -1;
}


/* =========================================================
   FILE MAINTENANCE VIDE
   ========================================================= */

void file_maintenance_vide(file_maintenance *FM)
{
    *FM = NULL;
}


/* =========================================================
   ENFILER MACHINE MAINTENUE
   ========================================================= */

void enfiler_maintenance(file_maintenance *FM,
                         machine_maintenue MM)
{
    noeud_file_maintenance *Nouv;
    noeud_file_maintenance *P;

    Nouv = malloc(sizeof(noeud_file_maintenance));

    if (Nouv == NULL)
    {
        printf("Erreur allocation memoire.\n");
        exit(1);
    }

    Nouv->MM = MM;
    Nouv->suiv = NULL;

    if (*FM == NULL)
    {
        *FM = Nouv;
        return;
    }

    P = *FM;

    while (P->suiv != NULL)
        P = P->suiv;

    P->suiv = Nouv;
}


int technicien_deja_affecte(affectation A[], int Naff, char nomTechnicien[])
{
    int i;
    for (i = 0; i < Naff; i++)
        if (strcmp(A[i].nom_technicien, nomTechnicien) == 0)
            return 1;
    return 0;
}


/* =========================================================
   CONSTRUIRE GESTION MAINTENANCE
   ========================================================= */

void construire_gestion_maintenance(machine T[], int N,
                                    file F,
                                    technicien Ttech[],
                                    int Ntech,
                                    file_maintenance *FM,
                                    affectation A[], int *Naff)
{
    int i, indice, indiceAffectation, indiceTech;
    machine_maintenue MM;
    file P;
    bool nouvelleDemande;

    file_maintenance_vide(FM);

    for (i = 0; i < N; i++)
    {
        if (strcmp(T[i].etat, "En maintenance") == 0)
        {
            MM.M = T[i];
            MM.M.rapport.dates = copier_pile(T[i].rapport.dates);

            nouvelleDemande = false;
            P = F;
            while (P != NULL)
            {
                if (P->M == &T[i])
                {
                    nouvelleDemande = true;
                    break;
                }
                P = P->suiv;
            }

            /* 1) Recuperer une affectation deja sauvegardee */
            indiceAffectation = chercher_affectation(A, *Naff, T[i].nom);
            if (indiceAffectation != -1)
            {
                strcpy(MM.nom_technicien,
                       A[indiceAffectation].nom_technicien);
                indiceTech = chercher_technicien_par_nom(
                    Ttech, Ntech, MM.nom_technicien);
                if (indiceTech != -1)
                    Ttech[indiceTech].disponibilite = false;
            }
            else
            {
                /* 2) Recuperation approximative pour les anciennes
                   maintenances creees avant affectations.txt : si un
                   technicien de la categorie est deja indisponible,
                   on le rattache a cette machine. */
                indiceTech = -1;

                /* Pour une ancienne maintenance sans fichier d'affectation,
                   tenter de retrouver son technicien indisponible. Ne pas
                   faire cette inference pour une nouvelle panne. */
                if (!nouvelleDemande)
                {
                    for (indice = 0; indice < Ntech; indice++)
                    {
                        if (strcmp(Ttech[indice].categorie, T[i].categorie) == 0 &&
                            Ttech[indice].disponibilite == false &&
                            !technicien_deja_affecte(A, *Naff, Ttech[indice].nom))
                        {
                            indiceTech = indice;
                            break;
                        }
                    }
                }

                /* Sinon affecter un technicien disponible */
                if (indiceTech == -1)
                    indiceTech = affecter_technicien(T[i], Ttech, Ntech);

                if (indiceTech != -1)
                {
                    strcpy(MM.nom_technicien, Ttech[indiceTech].nom);
                    ajouter_ou_modifier_affectation(
                        A, Naff, T[i].nom, Ttech[indiceTech].nom);
                }
                else
                {
                    strcpy(MM.nom_technicien,
                           "Aucun technicien disponible");
                }
            }

            enfiler_maintenance(FM, MM);
        }
    }
}


/* =========================================================
   AFFICHER FILE MAINTENANCE
   ========================================================= */

void afficher_file_maintenance(file_maintenance FM)
{
    int num = 1;

    printf("\n");
    printf("============================================\n");
    printf("          GESTION DE MAINTENANCE\n");
    printf("============================================\n");

    if (FM == NULL)
        printf("\nAucune machine dans la maintenance.\n");

    while (FM != NULL)
    {
        printf("\nMACHINE MAINTENUE %d\n", num);
        printf("--------------------------------------------\n");

        afficher_machine(FM->MM.M);

        printf("Technicien  : %s\n",
               FM->MM.nom_technicien);

        FM = FM->suiv;
        num++;
    }

    printf("\n============================================\n");
}


/* =========================================================
   LIBERER FILE MAINTENANCE
   ========================================================= */

void liberer_file_maintenance(file_maintenance *FM)
{
    noeud_file_maintenance *temp;

    while (*FM != NULL)
    {
        temp = *FM;
        *FM = (*FM)->suiv;

        liberer_pile(&temp->MM.M.rapport.dates);

        free(temp);
    }
}


/* =========================================================
   AFFICHER MATRICE FINALE
   ========================================================= */

void afficher_matrice(machine **M,
                      int lignes,
                      int colonnes)
{
    int i;
    int j;

    printf("\n");
    printf("============================================\n");
    printf("          MATRICE FINALE\n");
    printf("============================================\n");

    for (i = 0; i < lignes; i++)
    {
        printf("\nLIGNE %d\n", i + 1);
        printf("--------------------------------------------\n");

        for (j = 0; j < colonnes; j++)
        {
            printf("\nColonne %d :\n", j + 1);

            if (M[i][j].ID == 0)
                printf("[VIDE]\n");
            else
                afficher_machine(M[i][j]);
        }
    }

    printf("\n============================================\n");
}


/* =========================================================
   LIBERER MATRICE
   ========================================================= */

void liberer_matrice(machine **M,
                     int lignes,
                     int colonnes)
{
    int i;
    int j;

    if (M == NULL)
        return;

    for (i = 0; i < lignes; i++)
    {
        for (j = 0; j < colonnes; j++)
            liberer_pile(&M[i][j].rapport.dates);

        free(M[i]);
    }

    free(M);
}


/* =========================================================
   STATISTIQUES
   ========================================================= */

void afficher_statistiques(machine T[], int N,
                           technicien Ttech[], int Ntech,
                           reparation TR[], int Nrep)
{
    int i;
    int marche = 0;
    int panne = 0;
    int maintenance = 0;
    int evenements = 0;
    int interventions = 0;
    pile p;

    for (i = 0; i < N; i++)
    {
        if (strcmp(T[i].etat, "En marche") == 0)
            marche++;
        else if (strcmp(T[i].etat, "En panne") == 0)
            panne++;
        else if (strcmp(T[i].etat, "En maintenance") == 0)
            maintenance++;

        for (p = T[i].rapport.dates; p != NULL; p = p->suiv)
            evenements++;
    }

    /* Compter uniquement les reparations effectivement appliquees. */
    for (i = 0; i < Nrep; i++)
    {
        if (TR[i].appliquee)
            interventions++;
    }

    printf("\n");
    printf("============================================\n");
    printf("              STATISTIQUES\n");
    printf("============================================\n");

    printf("Machines en marche       : %d\n", marche);
    printf("Machines en panne        : %d\n", panne);
    printf("Machines en maintenance  : %d\n", maintenance);

    printf("Taux de disponibilite    : %.1f %%\n",
           N > 0 ? 100.0 * marche / N : 0.0);

    printf("Interventions realisees  : %d\n", interventions);
    printf("Evenements d'historique  : %d\n", evenements);

    printf("\nActivite des techniciens :\n");

    if (Ntech == 0)
        printf("  Aucun technicien.\n");
    else
    {
        for (i = 0; i < Ntech; i++)
        {
            printf("  %-12s (%-12s) : %d intervention(s) - %s\n",
                   Ttech[i].nom,
                   Ttech[i].categorie,
                   Ttech[i].nb_interventions,
                   Ttech[i].disponibilite ? "Disponible" : "Non disponible");
        }
    }

    printf("\nEtat du stock :\n");
    printf("  Stock non gere dans la version actuelle du programme.\n");

    printf("============================================\n");
}



/* =========================================================
   FONCTIONS ARBRE BINAIRE CHAINE
   ========================================================= */

void arbre_vide(arbre *A)
{
    *A = NULL;
}

arbre creer_noeud_arbre(machine M)
{
    arbre nouv;

    nouv = malloc(sizeof(noeud_arbre));

    if (nouv == NULL)
    {
        printf("Erreur allocation memoire arbre.\n");
        exit(1);
    }

    nouv->M = M;
    nouv->M.rapport.dates = copier_pile(M.rapport.dates);
    nouv->gauche = NULL;
    nouv->droit = NULL;

    return nouv;
}

/* Arbre binaire de recherche :
   ID plus petit -> gauche
   ID plus grand ou egal -> droit */
void inserer_arbre(arbre *A, machine M)
{
    if (*A == NULL)
    {
        *A = creer_noeud_arbre(M);
        return;
    }

    if (M.ID < (*A)->M.ID)
        inserer_arbre(&(*A)->gauche, M);
    else
        inserer_arbre(&(*A)->droit, M);
}

/* Construction de deux arbres :
   arbreImmobiles : mobile = 0
   arbreMobiles   : mobile = 1 */
void construire_arbres_mobilite(machine T[], int N,
                                 arbre *arbreImmobiles,
                                 arbre *arbreMobiles)
{
    int i;

    arbre_vide(arbreImmobiles);
    arbre_vide(arbreMobiles);

    for (i = 0; i < N; i++)
    {
        if (T[i].mobile == 1)
            inserer_arbre(arbreMobiles, T[i]);
        else
            inserer_arbre(arbreImmobiles, T[i]);
    }
}

void afficher_arbre_infixe(arbre A)
{
    if (A != NULL)
    {
        afficher_arbre_infixe(A->gauche);

        printf("\n--------------------------------------------\n");
        afficher_machine(A->M);

        afficher_arbre_infixe(A->droit);
    }
}

void afficher_arbres_mobilite(arbre arbreImmobiles,
                              arbre arbreMobiles)
{
    printf("\n");
    printf("============================================\n");
    printf("       ARBRE DES MACHINES IMMOBILES\n");
    printf("============================================\n");

    if (arbreImmobiles == NULL)
        printf("\nAucune machine immobile.\n");
    else
        afficher_arbre_infixe(arbreImmobiles);

    printf("\n============================================\n");
    printf("        ARBRE DES MACHINES MOBILES\n");
    printf("============================================\n");

    if (arbreMobiles == NULL)
        printf("\nAucune machine mobile.\n");
    else
        afficher_arbre_infixe(arbreMobiles);

    printf("\n============================================\n");
}

void liberer_arbre(arbre *A)
{
    if (*A != NULL)
    {
        liberer_arbre(&(*A)->gauche);
        liberer_arbre(&(*A)->droit);

        liberer_pile(&(*A)->M.rapport.dates);
        free(*A);

        *A = NULL;
    }
}


/* =========================================================
   MAIN
   ========================================================= */

int main()
{
    machine *T;
    machine **M;

    technicien *Ttech;
    reparation *TR;
    affectation *A;

    file F;
    file_maintenance FM;

    arbre arbreImmobiles;
    arbre arbreMobiles;

    int N;
    int Ntech;
    int Nrep;
    int Naff;

    int lignes;
    int colonnes;

    char categories[256][256];

    int i;


    /* =========================
       LECTURE MACHINES
       ========================= */

    T = lire_machines("machines.txt", &N);

    if (T == NULL)
        return 1;

    if (N == 0)
    {
        printf("Aucune machine trouvee.\n");
        free(T);
        return 1;
    }


    /* =========================
       LECTURE TECHNICIENS
       ========================= */

    Ttech = lire_techniciens("technicien.txt", &Ntech);

    if (Ttech == NULL)
    {
        printf("\nAttention : aucun technicien charge.\n");
        Ntech = 0;
    }

    /* Charger les affectations sauvegardees entre les executions */
    A = lire_affectations("affectations.txt", &Naff);
    if (A == NULL)
    {
        printf("Erreur lecture affectations.txt\n");
        Naff = 0;
        A = malloc(500 * sizeof(affectation));
        if (A == NULL) return 1;
    }


    /* =========================
       AFFICHAGE TECHNICIENS
       ========================= */

    afficher_tableau_techniciens(Ttech, Ntech);


    /* =========================
       CONSTRUIRE FILE DES DEMANDES
       Avant de changer les etats
       ========================= */

    construire_file_demandes(T, N, &F);


    /* =========================
       TABLEAU DEMANDE
       Les machines En panne deviennent
       En maintenance
       ========================= */

    gestion_de_demande(T, N);


    /* =========================
       SAUVEGARDER LES NOUVEAUX ETATS
       DANS machines.txt
       ========================= */

    sauvegarder_machines("machines.txt", T, N);


    /* =========================
       AFFICHER FILE
       ========================= */

    afficher_file(F);


    /* =========================
       GESTION DE MAINTENANCE
       ========================= */

    construire_gestion_maintenance(
        T, N,
        F,
        Ttech,
        Ntech,
        &FM,
        A,
        &Naff
    );


    /* =========================
       LIRE ET APPLIQUER LES REPARATIONS
       ========================= */

    TR = lire_reparations("reparation.txt", &Nrep);

    if (TR != NULL && Nrep > 0)
    {
        appliquer_reparations(T, N, &FM, TR, Nrep,
                              Ttech, Ntech, A, &Naff);

        /* Garder seulement les reparations non encore appliquees */
        sauvegarder_reparations_non_appliquees(
            "reparation.txt", TR, Nrep);

        /* Enregistrer les nouveaux etats et les nouvelles piles */
        sauvegarder_machines("machines.txt", T, N);
    }

    /* Sauvegarder les affectations restantes */
    sauvegarder_affectations("affectations.txt", A, Naff);


    /* =========================
       SAUVEGARDER TECHNICIENS
       ========================= */

    if (Ttech != NULL)
    {
        sauvegarder_techniciens(
            "technicien.txt",
            Ttech,
            Ntech
        );
    }


    /* =========================
       AFFICHER FILE MAINTENANCE
       ========================= */

    afficher_file_maintenance(FM);


    /* =========================
       AFFICHER TECHNICIENS APRES AFFECTATION
       ========================= */

    printf("\nTABLEAU DES TECHNICIENS APRES AFFECTATION\n");

    afficher_tableau_techniciens(Ttech, Ntech);


    /* =========================
       STATISTIQUES
       ========================= */

    afficher_statistiques(T, N, Ttech, Ntech, TR, Nrep);


    /* =========================
       ARBRES BINAIRES
       ========================= */

    construire_arbres_mobilite(
        T, N,
        &arbreImmobiles,
        &arbreMobiles
    );

    afficher_arbres_mobilite(
        arbreImmobiles,
        arbreMobiles
    );

    /* =========================
       DIMENSIONS MATRICE
       ========================= */

    calculer_dimensions(
        T,
        N,
        &lignes,
        &colonnes,
        categories
    );


    /* =========================
       CREATION MATRICE
       ========================= */

    M = creer_matrice(lignes, colonnes);

    if (M == NULL)
    {
        liberer_file(&F);
        liberer_file_maintenance(&FM);

        for (i = 0; i < N; i++)
            liberer_pile(&T[i].rapport.dates);

        free(T);
        free(Ttech);

        return 1;
    }


    /* =========================
       REMPLISSAGE MATRICE
       ========================= */

    remplir_matrice(
        T,
        N,
        M,
        lignes,
        colonnes,
        categories
    );


    /* =========================
       AFFICHAGE MATRICE
       ========================= */

    afficher_matrice(M, lignes, colonnes);


    /* =========================
       LIBERATION FILES
       ========================= */

    liberer_file(&F);
    liberer_file_maintenance(&FM);


    /* =========================
       LIBERATION ARBRES
       ========================= */

    liberer_arbre(&arbreImmobiles);
    liberer_arbre(&arbreMobiles);

    /* =========================
       LIBERATION MACHINES
       ========================= */

    for (i = 0; i < N; i++)
        liberer_pile(&T[i].rapport.dates);

    free(T);


    /* =========================
       LIBERATION TECHNICIENS
       ========================= */

    free(Ttech);
    free(TR);
    free(A);


    /* =========================
       LIBERATION MATRICE
       ========================= */

    liberer_matrice(M, lignes, colonnes);

    return 0;
}