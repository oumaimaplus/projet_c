#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

typedef struct date {
  int jour;
  int mois;
  int annee;
} date;

typedef struct noeud noeud;
typedef noeud *pile;

struct noeud {
  date val;
  pile suiv;
};

typedef struct probleme {
  char type[256];
  int degree;
} probleme;

typedef struct rapport {
  probleme probleme;
  pile dates;
} rapport;

typedef struct machine {
  long ID;
  char nom[256];
  char categorie[256];
  char etat[256];
  int mobile;
  rapport rapport;
} machine;

typedef struct technicien {
  int cin;
  char nom[256];
  char categorie[256];
  bool disponibilite;
  int nb_interventions;
} technicien;

typedef struct machine_maintenue {
  machine M;
  char nom_technicien[256];
} machine_maintenue;

typedef struct noeud_arbre noeud_arbre;
typedef noeud_arbre *arbre;

struct noeud_arbre {
  machine M;
  arbre gauche;
  arbre droit;
};

typedef struct reparation {
  char nom_machine[256];
  double prix;
  date date_fin;
  bool appliquee;
  char etat_reparation[50];
} reparation;

typedef struct affectation {
  char nom_machine[256];
  char nom_technicien[256];
} affectation;

void ajouter_historique(char nomFichier[], machine M, date D, double prix,
                        char nomTechnicien[], char ancienEtat[],
                        char nouvelEtat[]) {
  FILE *f = fopen(nomFichier, "a");

  if (f == NULL) {
    printf("Erreur : impossible d'ouvrir %s\n", nomFichier);
    return;
  }

  fprintf(f, "%s|%02d/%02d/%04d|%.3f|%s|%s|%s|%s|%d\n", M.nom, D.jour, D.mois,
          D.annee, prix, nomTechnicien, ancienEtat, nouvelEtat,
          M.rapport.probleme.type, M.rapport.probleme.degree);

  fclose(f);
}

int copier_fichier(char source[], char destination[]) {
  FILE *fs = fopen(source, "rb");
  FILE *fd = fopen(destination, "wb");
  char tampon[4096];
  size_t n;
  int existe = 0;

  if (fd == NULL) {
    printf("Erreur : impossible de creer %s\n", destination);
    if (fs != NULL)
      fclose(fs);
    return 0;
  }

  if (fs != NULL) {
    existe = 1;
    while ((n = fread(tampon, 1, sizeof(tampon), fs)) > 0)
      fwrite(tampon, 1, n, fd);
    fclose(fs);
  }

  fclose(fd);
  return existe;
}

typedef struct noeud_file noeud_file;
typedef noeud_file *file;

struct noeud_file {
  machine *M;
  file suiv;
};

typedef struct noeud_file_maintenance noeud_file_maintenance;
typedef noeud_file_maintenance *file_maintenance;

struct noeud_file_maintenance {
  machine_maintenue MM;
  file_maintenance suiv;
};

void pile_vide(pile *P) { *P = NULL; }

void empiler(pile *P, date D) {
  pile nouv;

  nouv = malloc(sizeof(noeud));

  if (nouv == NULL) {
    printf("Erreur allocation memoire.\n");
    exit(1);
  }

  nouv->val = D;
  nouv->suiv = *P;
  *P = nouv;
}

void liberer_pile(pile *P) {
  pile temp;

  while (*P != NULL) {
    temp = *P;
    *P = (*P)->suiv;
    free(temp);
  }
}

pile copier_pile(pile P) {
  pile resultat = NULL;
  pile fin = NULL;
  pile nouv;

  while (P != NULL) {
    nouv = malloc(sizeof(noeud));

    if (nouv == NULL) {
      liberer_pile(&resultat);
      exit(1);
    }

    nouv->val = P->val;
    nouv->suiv = NULL;

    if (resultat == NULL) {
      resultat = nouv;
    } else {
      fin->suiv = nouv;
    }

    fin = nouv;
    P = P->suiv;
  }

  return resultat;
}

date convertir_date(char chaine[]) {
  date D;

  D.jour = 0;
  D.mois = 0;
  D.annee = 0;

  sscanf(chaine, "%d/%d/%d", &D.jour, &D.mois, &D.annee);

  return D;
}

void charger_dates(pile *P, char chaine[]) {
  char *token;
  pile nouv;
  pile fin = NULL;
  date D;

  pile_vide(P);
  token = strtok(chaine, ";");

  while (token != NULL) {
    D = convertir_date(token);

    if (!(D.jour == 0 && D.mois == 0 && D.annee == 0)) {
      nouv = malloc(sizeof(noeud));
      if (nouv == NULL) {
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

machine *lire_machines(char nomFichier[], int *N) {
  FILE *f;
  machine *T = NULL;
  machine *temp;

  char ligne[1000];
  char *token;

  int capacite = 10;
  int i = 0;

  *N = 0;

  f = fopen(nomFichier, "r");

  if (f == NULL) {
    printf("Erreur : impossible d'ouvrir %s\n", nomFichier);
    return NULL;
  }

  T = malloc(capacite * sizeof(machine));

  if (T == NULL) {
    fclose(f);
    return NULL;
  }

  while (fgets(ligne, sizeof(ligne), f) != NULL) {
    if (strlen(ligne) <= 1)
      continue;

    if (i >= capacite) {
      capacite *= 2;

      temp = realloc(T, capacite * sizeof(machine));

      if (temp == NULL) {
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

    char datesTexte[500];
    strcpy(datesTexte, "");

    token = strtok(NULL, "|");

    if (token != NULL)
      strcpy(datesTexte, token);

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

technicien *lire_techniciens(char nomFichier[], int *N) {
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

  if (f == NULL) {
    printf("Erreur : impossible d'ouvrir %s\n", nomFichier);
    return NULL;
  }

  T = malloc(capacite * sizeof(technicien));

  if (T == NULL) {
    fclose(f);
    return NULL;
  }

  while (fgets(ligne, sizeof(ligne), f) != NULL) {
    ligne[strcspn(ligne, "\r\n")] = '\0';

    if (strlen(ligne) == 0)
      continue;

    if (sscanf(ligne, "%d|%255[^|]|%255[^|]|%d", &x.cin, x.nom, x.categorie,
               &disponible) != 4) {
      continue;
    }

    if (i >= capacite) {
      capacite *= 2;

      temp = realloc(T, capacite * sizeof(technicien));

      if (temp == NULL) {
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

int chercher_categorie(char categories[][256], int nbCategories,
                       char categorie[]) {
  int i;

  for (i = 0; i < nbCategories; i++) {
    if (strcmp(categories[i], categorie) == 0)
      return i;
  }

  return -1;
}

void calculer_dimensions(machine T[], int N, int *lignes, int *colonnes,
                         char categories[][256]) {
  int compte[256];
  int nbCategories = 0;

  int i;
  int indice;

  *lignes = 0;

  for (i = 0; i < 256; i++)
    compte[i] = 0;

  for (i = 0; i < N; i++) {
    indice = chercher_categorie(categories, nbCategories, T[i].categorie);

    if (indice == -1) {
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

machine **creer_matrice(int lignes, int colonnes) {
  machine **M;

  int i;
  int j;

  M = malloc(lignes * sizeof(machine *));

  if (M == NULL)
    return NULL;

  for (i = 0; i < lignes; i++) {
    M[i] = malloc(colonnes * sizeof(machine));

    if (M[i] == NULL) {
      for (j = 0; j < i; j++)
        free(M[j]);

      free(M);
      return NULL;
    }
  }

  for (i = 0; i < lignes; i++) {
    for (j = 0; j < colonnes; j++) {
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

void remplir_matrice(machine T[], int N, machine **M, int lignes, int colonnes,
                     char categories[][256]) {
  int position[256];

  int i;
  int j;
  int k;

  for (j = 0; j < colonnes; j++)
    position[j] = 0;

  for (i = 0; i < N; i++) {
    j = chercher_categorie(categories, colonnes, T[i].categorie);

    if (j != -1) {
      k = position[j];

      if (k < lignes) {
        M[k][j].ID = T[i].ID;
        M[k][j].mobile = T[i].mobile;

        strcpy(M[k][j].nom, T[i].nom);
        strcpy(M[k][j].categorie, T[i].categorie);
        strcpy(M[k][j].etat, T[i].etat);

        strcpy(M[k][j].rapport.probleme.type, T[i].rapport.probleme.type);

        M[k][j].rapport.probleme.degree = T[i].rapport.probleme.degree;

        M[k][j].rapport.dates = copier_pile(T[i].rapport.dates);

        position[j]++;
      }
    }
  }
}

void afficher_dates(pile P) {
  while (P != NULL) {
    printf("%02d/%02d/%04d", P->val.jour, P->val.mois, P->val.annee);

    if (P->suiv != NULL)
      printf(" -> ");

    P = P->suiv;
  }
}

void afficher_machine(machine M) {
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

void sauvegarder_machines(char nomFichier[], machine T[], int N) {
  FILE *f;
  int i;
  pile P;

  f = fopen(nomFichier, "w");

  if (f == NULL) {
    printf("Erreur sauvegarde machines.\n");
    return;
  }

  for (i = 0; i < N; i++) {
    fprintf(f, "%ld|%s|%s|%s|%s|%d|", T[i].ID, T[i].nom, T[i].categorie,
            T[i].etat, T[i].rapport.probleme.type,
            T[i].rapport.probleme.degree);

    P = T[i].rapport.dates;
    if (P == NULL)
      fprintf(f, "00/00/0000");
    else {
      while (P != NULL) {
        fprintf(f, "%02d/%02d/%04d", P->val.jour, P->val.mois, P->val.annee);

        if (P->suiv != NULL)
          fprintf(f, ";");

        P = P->suiv;
      }
    }

    fprintf(f, "|%d\n", T[i].mobile);
  }

  fclose(f);
}

int chercher_affectation(affectation A[], int Naff, char nomMachine[]) {
  int i;
  for (i = 0; i < Naff; i++)
    if (strcmp(A[i].nom_machine, nomMachine) == 0)
      return i;
  return -1;
}

void ajouter_ou_modifier_affectation(affectation A[], int *Naff,
                                     char nomMachine[], char nomTechnicien[]) {
  int k = chercher_affectation(A, *Naff, nomMachine);
  if (k == -1) {
    if (*Naff >= 500)
      return;
    k = (*Naff)++;
  }
  strcpy(A[k].nom_machine, nomMachine);
  strcpy(A[k].nom_technicien, nomTechnicien);
}

void supprimer_affectation(affectation A[], int *Naff, char nomMachine[]) {
  int k = chercher_affectation(A, *Naff, nomMachine);
  int i;
  if (k == -1)
    return;
  for (i = k; i < *Naff - 1; i++)
    A[i] = A[i + 1];
  (*Naff)--;
}

int chercher_technicien_par_nom(technicien Ttech[], int Ntech, char nom[]) {
  int i;
  for (i = 0; i < Ntech; i++)
    if (strcmp(Ttech[i].nom, nom) == 0)
      return i;
  return -1;
}

reparation *lire_reparations(char nomFichier[], int *Nrep) {
  FILE *f;
  reparation *TR = NULL;
  reparation *temp;
  char ligne[1000];
  char dateTexte[100];
  int capacite = 10;
  int n = 0;

  *Nrep = 0;
  f = fopen(nomFichier, "r");

  if (f == NULL) {
    f = fopen(nomFichier, "w");
    if (f != NULL)
      fclose(f);
    printf("Fichier %s cree. Ajoutez les reparations dedans.\n", nomFichier);
    return NULL;
  }

  TR = malloc(capacite * sizeof(reparation));
  if (TR == NULL) {
    fclose(f);
    return NULL;
  }

  while (fgets(ligne, sizeof(ligne), f) != NULL) {
    ligne[strcspn(ligne, "\r\n")] = '\0';
    if (ligne[0] == '\0')
      continue;

    if (n >= capacite) {
      capacite *= 2;
      temp = realloc(TR, capacite * sizeof(reparation));
      if (temp == NULL) {
        free(TR);
        fclose(f);
        return NULL;
      }
      TR = temp;
    }

    {
      char etatTexte[50];
      int nbChamps;

      nbChamps = sscanf(ligne, "%255[^|]|%lf|%99[^|]|%49[^|]",
                        TR[n].nom_machine, &TR[n].prix, dateTexte, etatTexte);

      if (nbChamps == 4 || nbChamps == 3) {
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

noeud_file_maintenance *chercher_machine_maintenance(file_maintenance FM,
                                                     char nomMachine[]) {
  while (FM != NULL) {
    if (strcmp(FM->MM.M.nom, nomMachine) == 0)
      return FM;
    FM = FM->suiv;
  }
  return NULL;
}

void retirer_machine_maintenance(file_maintenance *FM, char nomMachine[]) {
  noeud_file_maintenance *P = *FM;
  noeud_file_maintenance *precedent = NULL;

  while (P != NULL) {
    if (strcmp(P->MM.M.nom, nomMachine) == 0) {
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

void appliquer_reparations(machine T[], int N, file_maintenance *FMp,
                           reparation TR[], int Nrep, technicien Ttech[],
                           int Ntech, affectation A[], int *Naff) {
  file_maintenance FM;
  int i, j;
  int indiceMachine;
  noeud_file_maintenance *noeudTrouve;

  for (i = 0; i < Nrep; i++) {
    if (strcmp(TR[i].etat_reparation, "reparee") != 0)
      continue;

    FM = *FMp;
    noeudTrouve = chercher_machine_maintenance(FM, TR[i].nom_machine);

    if (noeudTrouve == NULL)
      continue;

    indiceMachine = -1;
    for (j = 0; j < N; j++) {
      if (strcmp(T[j].nom, TR[i].nom_machine) == 0) {
        indiceMachine = j;
        break;
      }
    }

    if (indiceMachine == -1) {
      printf("\nErreur : machine %s introuvable dans le tableau.\n",
             TR[i].nom_machine);
      continue;
    }

    ajouter_historique("copie_historique.txt", T[indiceMachine], TR[i].date_fin,
                       TR[i].prix, noeudTrouve->MM.nom_technicien,
                       "En maintenance", "En marche");

    strcpy(T[indiceMachine].etat, "En marche");

    empiler(&T[indiceMachine].rapport.dates, TR[i].date_fin);

    strcpy(noeudTrouve->MM.M.etat, "En marche");
    liberer_pile(&noeudTrouve->MM.M.rapport.dates);
    noeudTrouve->MM.M.rapport.dates =
        copier_pile(T[indiceMachine].rapport.dates);

    if (strcmp(noeudTrouve->MM.nom_technicien, "Aucun technicien disponible") !=
            0 &&
        strcmp(noeudTrouve->MM.nom_technicien, "Technicien deja affecte") !=
            0) {
      for (j = 0; j < Ntech; j++) {
        if (strcmp(Ttech[j].nom, noeudTrouve->MM.nom_technicien) == 0) {
          Ttech[j].disponibilite = true;
          Ttech[j].nb_interventions++;
          break;
        }
      }
    }

    supprimer_affectation(A, Naff, TR[i].nom_machine);
    TR[i].appliquee = true;
    retirer_machine_maintenance(FMp, TR[i].nom_machine);
  }
}

void gestion_de_demande(machine T[], int N) {
  int i;

  for (i = 0; i < N; i++) {
    if (strcmp(T[i].etat, "En panne") == 0)
      strcpy(T[i].etat, "En maintenance");
  }
}

void file_vide(file *F) { *F = NULL; }

void enfiler_priorite(file *F, machine *M) {
  noeud_file *Nouv;
  noeud_file *P;

  Nouv = malloc(sizeof(noeud_file));

  if (Nouv == NULL) {
    printf("Erreur allocation memoire.\n");
    exit(1);
  }

  Nouv->M = M;
  Nouv->suiv = NULL;

  if (*F == NULL) {
    *F = Nouv;
    return;
  }

  if (M->rapport.probleme.degree > (*F)->M->rapport.probleme.degree) {
    Nouv->suiv = *F;
    *F = Nouv;
    return;
  }

  P = *F;

  while (P->suiv != NULL &&
         P->suiv->M->rapport.probleme.degree >= M->rapport.probleme.degree) {
    P = P->suiv;
  }

  Nouv->suiv = P->suiv;
  P->suiv = Nouv;
}

void construire_file_demandes(machine T[], int N, file *F) {
  int i;

  file_vide(F);

  for (i = 0; i < N; i++) {
    if (strcmp(T[i].etat, "En panne") == 0)
      enfiler_priorite(F, &T[i]);
  }
}

void afficher_file(file F) {
  int num = 1;

  printf("\n");
  printf("============================================\n");
  printf("             FILE DES DEMANDES\n");
  printf("        ORDRE DE PRIORITE DECROISSANT\n");
  printf("============================================\n");

  if (F == NULL)
    printf("\nAucune demande.\n");

  while (F != NULL) {
    printf("\nDEMANDE %d\n", num);
    printf("--------------------------------------------\n");

    afficher_machine(*(F->M));

    F = F->suiv;
    num++;
  }

  printf("\n============================================\n");
}

void liberer_file(file *F) {
  noeud_file *temp;

  while (*F != NULL) {
    temp = *F;
    *F = (*F)->suiv;
    free(temp);
  }
}

int affecter_technicien(machine M, technicien Ttech[], int Ntech) {
  int i;

  for (i = 0; i < Ntech; i++) {
    if (strcmp(Ttech[i].categorie, M.categorie) == 0 &&
        Ttech[i].disponibilite == true) {
      Ttech[i].disponibilite = false;

      return i;
    }
  }

  return -1;
}

void file_maintenance_vide(file_maintenance *FM) { *FM = NULL; }

void enfiler_maintenance(file_maintenance *FM, machine_maintenue MM) {
  noeud_file_maintenance *Nouv;
  noeud_file_maintenance *P;

  Nouv = malloc(sizeof(noeud_file_maintenance));

  if (Nouv == NULL) {
    printf("Erreur allocation memoire.\n");
    exit(1);
  }

  Nouv->MM = MM;
  Nouv->suiv = NULL;

  if (*FM == NULL ||
      MM.M.rapport.probleme.degree >
          (*FM)->MM.M.rapport.probleme.degree) {
    Nouv->suiv = *FM;
    *FM = Nouv;
    return;
  }

  P = *FM;

  while (P->suiv != NULL &&
         P->suiv->MM.M.rapport.probleme.degree >=
             MM.M.rapport.probleme.degree)
    P = P->suiv;

  Nouv->suiv = P->suiv;
  P->suiv = Nouv;
}

int technicien_deja_affecte(affectation A[], int Naff, char nomTechnicien[]) {
  int i;
  for (i = 0; i < Naff; i++)
    if (strcmp(A[i].nom_technicien, nomTechnicien) == 0)
      return 1;
  return 0;
}

void construire_gestion_maintenance(machine T[], int N, file F,
                                    technicien Ttech[], int Ntech,
                                    file_maintenance *FM, affectation A[],
                                    int *Naff) {
  int i, indice, indiceAffectation, indiceTech;
  machine_maintenue MM;
  file P;
  bool nouvelleDemande;

  file_maintenance_vide(FM);

  for (i = 0; i < N; i++) {
    if (strcmp(T[i].etat, "En maintenance") == 0) {
      MM.M = T[i];
      MM.M.rapport.dates = copier_pile(T[i].rapport.dates);

      nouvelleDemande = false;
      P = F;
      while (P != NULL) {
        if (P->M == &T[i]) {
          nouvelleDemande = true;
          break;
        }
        P = P->suiv;
      }

      indiceAffectation = chercher_affectation(A, *Naff, T[i].nom);
      if (indiceAffectation != -1) {
        strcpy(MM.nom_technicien, A[indiceAffectation].nom_technicien);
        indiceTech =
            chercher_technicien_par_nom(Ttech, Ntech, MM.nom_technicien);
        if (indiceTech != -1)
          Ttech[indiceTech].disponibilite = false;
      } else {
        indiceTech = -1;

        if (!nouvelleDemande) {
          for (indice = 0; indice < Ntech; indice++) {
            if (strcmp(Ttech[indice].categorie, T[i].categorie) == 0 &&
                Ttech[indice].disponibilite == false &&
                !technicien_deja_affecte(A, *Naff, Ttech[indice].nom)) {
              indiceTech = indice;
              break;
            }
          }
        }

        if (indiceTech == -1)
          indiceTech = affecter_technicien(T[i], Ttech, Ntech);

        if (indiceTech != -1) {
          strcpy(MM.nom_technicien, Ttech[indiceTech].nom);
          ajouter_ou_modifier_affectation(A, Naff, T[i].nom,
                                          Ttech[indiceTech].nom);
        } else {
          strcpy(MM.nom_technicien, "Aucun technicien disponible");
        }
      }

      enfiler_maintenance(FM, MM);
    }
  }
}

void afficher_file_maintenance(file_maintenance FM) {
  int num = 1;

  printf("\n");
  printf("============================================\n");
  printf("          GESTION DE MAINTENANCE\n");
  printf("============================================\n");

  if (FM == NULL)
    printf("\nAucune machine dans la maintenance.\n");

  while (FM != NULL) {
    printf("\nMACHINE MAINTENUE %d\n", num);
    printf("--------------------------------------------\n");

    afficher_machine(FM->MM.M);

    printf("Technicien  : %s\n", FM->MM.nom_technicien);

    FM = FM->suiv;
    num++;
  }

  printf("\n============================================\n");
}

void liberer_file_maintenance(file_maintenance *FM) {
  noeud_file_maintenance *temp;

  while (*FM != NULL) {
    temp = *FM;
    *FM = (*FM)->suiv;

    liberer_pile(&temp->MM.M.rapport.dates);

    free(temp);
  }
}

void afficher_matrice(machine **M, int lignes, int colonnes) {
  int i;
  int j;

  printf("\n");
  printf("============================================================\n");
  printf("                    MATRICE FINALE\n");
  printf("============================================================\n");

  printf("\n");
  printf("       ");
  for (j = 0; j < colonnes; j++)
    printf("| %-20s ", M[0][j].categorie);
  printf("|\n");

  for (j = 0; j < colonnes; j++)
    printf("-----------------------");
  printf("-\n");

  for (i = 0; i < lignes; i++) {
    printf("Ligne %d", i + 1);

    for (j = 0; j < colonnes; j++) {
      if (M[i][j].ID == 0)
        printf("| %-20s ", "VIDE");
      else
        printf("| %-20s ", M[i][j].nom);
    }

    printf("|\n");
  }

  printf("\n");
  printf("============================================================\n");
  printf("Details des machines :\n");
  printf("============================================================\n");

  for (i = 0; i < lignes; i++) {
    for (j = 0; j < colonnes; j++) {
      if (M[i][j].ID != 0) {
        printf("\n[%d,%d]\n", i + 1, j + 1);
        afficher_machine(M[i][j]);
      }
    }
  }

  printf("\n============================================================\n");
}

void liberer_matrice(machine **M, int lignes, int colonnes) {
  int i;
  int j;

  if (M == NULL)
    return;

  for (i = 0; i < lignes; i++) {
    for (j = 0; j < colonnes; j++)
      liberer_pile(&M[i][j].rapport.dates);

    free(M[i]);
  }

  free(M);
}

void afficher_statistiques(machine T[], int N, technicien Ttech[], int Ntech,
                           reparation TR[], int Nrep) {
  int i;
  int marche = 0;
  int panne = 0;
  int maintenance = 0;
  int evenements = 0;
  int interventions = 0;
  pile p;

  for (i = 0; i < N; i++) {
    if (strcmp(T[i].etat, "En marche") == 0)
      marche++;
    else if (strcmp(T[i].etat, "En panne") == 0)
      panne++;
    else if (strcmp(T[i].etat, "En maintenance") == 0)
      maintenance++;

    for (p = T[i].rapport.dates; p != NULL; p = p->suiv)
      evenements++;
  }

  for (i = 0; i < Nrep; i++) {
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
  else {
    for (i = 0; i < Ntech; i++) {
      printf("  %-12s (%-12s) : %d intervention(s) - %s\n", Ttech[i].nom,
             Ttech[i].categorie, Ttech[i].nb_interventions,
             Ttech[i].disponibilite ? "Disponible" : "Non disponible");
    }
  }

  printf("\nEtat du stock :\n");
  printf("  Stock non gere dans la version actuelle du programme.\n");

  printf("============================================\n");
}

void arbre_vide(arbre *A) { *A = NULL; }

arbre creer_noeud_arbre(machine M) {
  arbre nouv;

  nouv = malloc(sizeof(noeud_arbre));

  if (nouv == NULL) {
    printf("Erreur allocation memoire arbre.\n");
    exit(1);
  }

  nouv->M = M;
  nouv->M.rapport.dates = copier_pile(M.rapport.dates);
  nouv->gauche = NULL;
  nouv->droit = NULL;

  return nouv;
}

void inserer_arbre(arbre *A, machine M) {
  if (*A == NULL) {
    *A = creer_noeud_arbre(M);
    return;
  }

  if (M.ID < (*A)->M.ID)
    inserer_arbre(&(*A)->gauche, M);
  else
    inserer_arbre(&(*A)->droit, M);
}

void construire_arbres_mobilite(machine T[], int N, arbre *arbreImmobiles,
                                arbre *arbreMobiles) {
  int i;

  arbre_vide(arbreImmobiles);
  arbre_vide(arbreMobiles);

  for (i = 0; i < N; i++) {
    if (T[i].mobile == 1)
      inserer_arbre(arbreMobiles, T[i]);
    else
      inserer_arbre(arbreImmobiles, T[i]);
  }
}

void afficher_arbre_infixe(arbre A) {
  if (A != NULL) {
    afficher_arbre_infixe(A->gauche);

    printf("\n--------------------------------------------\n");
    afficher_machine(A->M);

    afficher_arbre_infixe(A->droit);
  }
}

void afficher_arbres_mobilite(arbre arbreImmobiles, arbre arbreMobiles) {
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

void liberer_arbre(arbre *A) {
  if (*A != NULL) {
    liberer_arbre(&(*A)->gauche);
    liberer_arbre(&(*A)->droit);

    liberer_pile(&(*A)->M.rapport.dates);
    free(*A);

    *A = NULL;
  }
}

int main() {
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

  FILE *test = fopen("machines.txt", "r");

  if (test != NULL)
    fclose(test);
  else if (chdir("..") != 0) {
    printf("Erreur : impossible d'ouvrir machines.txt\n");
    return 1;
  }

  if (!copier_fichier("machines.txt", "copie_machines.txt")) {
    printf("Erreur : impossible d'ouvrir machines.txt\n");
    return 1;
  }

  copier_fichier("historique.txt", "copie_historique.txt");

  T = lire_machines("copie_machines.txt", &N);

  if (T == NULL)
    return 1;

  if (N == 0) {
    printf("Aucune machine trouvee.\n");
    free(T);
    return 1;
  }

  Ttech = lire_techniciens("technicien.txt", &Ntech);

  if (Ttech == NULL) {
    printf("\nAttention : aucun technicien charge.\n");
    Ntech = 0;
  }

  Naff = 0;
  A = malloc(500 * sizeof(affectation));
  if (A == NULL)
    return 1;

  construire_file_demandes(T, N, &F);

  gestion_de_demande(T, N);

  sauvegarder_machines("copie_machines.txt", T, N);

  afficher_file(F);

  construire_gestion_maintenance(T, N, F, Ttech, Ntech, &FM, A, &Naff);

  printf("\n\n");
  printf("============================================\n");
  printf("   FILE APRES AFFECTATION DES TECHNICIENS\n");
  printf("   ORDRE DE PRIORITE DECROISSANT\n");
  printf("============================================\n");

  afficher_file_maintenance(FM);

  TR = lire_reparations("reparation.txt", &Nrep);

  if (TR != NULL && Nrep > 0) {
    appliquer_reparations(T, N, &FM, TR, Nrep, Ttech, Ntech, A, &Naff);

    sauvegarder_machines("copie_machines.txt", T, N);
  }

  printf("\n\n");
  printf("============================================\n");
  printf("   FILE APRES APPLICATION DES REPARATIONS\n");
  printf("============================================\n");

  afficher_file_maintenance(FM);

  afficher_statistiques(T, N, Ttech, Ntech, TR, Nrep);

  construire_arbres_mobilite(T, N, &arbreImmobiles, &arbreMobiles);

  afficher_arbres_mobilite(arbreImmobiles, arbreMobiles);

  calculer_dimensions(T, N, &lignes, &colonnes, categories);

  M = creer_matrice(lignes, colonnes);

  if (M == NULL) {
    liberer_file(&F);
    liberer_file_maintenance(&FM);

    for (i = 0; i < N; i++)
      liberer_pile(&T[i].rapport.dates);

    free(T);
    free(Ttech);

    return 1;
  }

  remplir_matrice(T, N, M, lignes, colonnes, categories);


  liberer_file(&F);
  liberer_file_maintenance(&FM);

  liberer_arbre(&arbreImmobiles);
  liberer_arbre(&arbreMobiles);

  for (i = 0; i < N; i++)
    liberer_pile(&T[i].rapport.dates);

  free(T);

  free(Ttech);
  free(TR);
  free(A);

  liberer_matrice(M, lignes, colonnes);

  return 0;
}
