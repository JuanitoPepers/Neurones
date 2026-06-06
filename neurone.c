#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>

#define CHAR_SIZE_MAX 10
#define UNDEFINED_INT -9999

typedef struct{
    int fonction_activation_index;

    float *entrees;
    float *poid_entrees;
    int nombre_entrees;

    float biais;

}Neurone_Data;

typedef struct Neurone Neurone;

/*typedef struct{
    Neurone* (*Cree_Neurone_manual_input)();
    Neurone* (*Cree_Neurone)(Neurone_Data *N);

    void (*Supprimer_Neurone)(Neurone *self);

    float (*fonction_entrees)(Neurone *self);
    float (*fonction_activation)(Neurone *self);
}Neurone_Function;*/

typedef struct Neurone{
    Neurone_Data data;
    //Neurone_Function *vtable;
}Neurone;

typedef struct{
    Neurone *liste_neurone;
    int nombre_neurone;
}Couche_Neurone;

typedef struct{
    int *index_de_sortie;
    int nombre_neurone_couche_1;
    int nombre_neurone_couche_2;
}Liaisons_Couche_Neurone;

typedef struct{
    Couche_Neurone *couche_neurone;
    int nombre_couche_neurone;
    Liaisons_Couche_Neurone *laisons_couche;
    int nombre_liaisons;
}Architecture_Neurone;

double Fonction_marche(double x);
double Fonction_affine(double x,double coeff,double biais);
double Fonction_ReLU(double x,double coeff_inferieur,double coeff_superieur);
double Fonction_sigmoid(double x);
double Fonction_hyperbolique(double x);

float Derivee_Sigmoid(float y) { return y * (1.0f - y); }
float Derivee_ReLU(float x) { return x > 0.0f ? 1.0f : 0.0f; }
float Derivee_Marche() { return 0.0f; } // pas dérivable
float Derivee_Affine() { return 1.0f; }
float Derivee_Tanh(float y) { return 1.0f - y*y; }


void Afficher_Neurone(const Neurone *n)
{
    if (n == NULL) {
        printf("Neurone NULL\n");
        return;
    }

    printf("  Fonction activation index : %d\n",
           n->data.fonction_activation_index);
    printf("  Nombre d'entrees          : %d\n",
           n->data.nombre_entrees);
    printf("  Biais                     : %.3f\n",
           n->data.biais);

    for (int i = 0; i < n->data.nombre_entrees; i++) {
        printf("    Entree[%d] = %.3f | Poids[%d] = %.3f\n",
               i,
               n->data.entrees[i],
               i,
               n->data.poid_entrees[i]);
    }
}

void Afficher_Couche_Neurone(const Couche_Neurone *couche, int index_couche)
{
    if (couche == NULL) {
        printf("Couche %d NULL\n", index_couche);
        return;
    }

    printf("===== Couche %d =====\n", index_couche);
    printf("Nombre de neurones : %d\n\n", couche->nombre_neurone);

    for (int i = 0; i < couche->nombre_neurone; i++) {
        printf(" Neurone %d :\n", i);
        Afficher_Neurone(&couche->liste_neurone[i]);
        printf("\n");
    }
}

void Afficher_Architecture(const Architecture_Neurone *arch)
{
    if (arch == NULL) {
        printf("Architecture NULL\n");
        return;
    }

    printf("========= Architecture Neuronale =========\n");
    printf("Nombre de couches   : %d\n", arch->nombre_couche_neurone);
    printf("Nombre de liaisons  : %d\n\n", arch->nombre_liaisons);

    for (int i = 0; i < arch->nombre_couche_neurone; i++) {
        Afficher_Couche_Neurone(&arch->couche_neurone[i], i);
    }

    printf("========= Liaisons =========\n");

    for (int i = 0; i < arch->nombre_liaisons; i++) {
        printf("Liaison %d : Couche %d -> Couche %d\n",
               i,
               arch->laisons_couche[i].nombre_neurone_couche_1,
               arch->laisons_couche[i].nombre_neurone_couche_2);
    }
}

//creer
Neurone Creer_Neurone(int fonction_activation_index,
                      int nombre_entrees,
                      float biais)
{
    Neurone n;

    n.data.fonction_activation_index = fonction_activation_index;
    n.data.nombre_entrees = nombre_entrees;
    n.data.biais = biais;

    n.data.entrees = malloc(sizeof(float) * nombre_entrees);
    n.data.poid_entrees = malloc(sizeof(float) * nombre_entrees);

    for (int i = 0; i < nombre_entrees; i++) {
        n.data.entrees[i] = 0.0f;
        n.data.poid_entrees[i] = 0.0f;
    }

    return n;
}

Couche_Neurone Creer_Couche_Neurone(int nombre_neurone,
                                   int nombre_entrees_par_neurone,
                                   int fonction_activation_index)
{
    Couche_Neurone couche;

    couche.nombre_neurone = nombre_neurone;
    couche.liste_neurone = malloc(sizeof(Neurone) * nombre_neurone);

    for (int i = 0; i < nombre_neurone; i++) {
        couche.liste_neurone[i] =
            Creer_Neurone(fonction_activation_index,
                          nombre_entrees_par_neurone,
                          0.0f);
    }

    return couche;
}

Liaisons_Couche_Neurone Creer_Liaison_Couche(int nb_neurone_couche_1,
                                             int nb_neurone_couche_2)
{
    Liaisons_Couche_Neurone liaison;

    liaison.nombre_neurone_couche_1 = nb_neurone_couche_1;
    liaison.nombre_neurone_couche_2 = nb_neurone_couche_2;

    liaison.index_de_sortie =
        malloc(sizeof(int) * nb_neurone_couche_1);

    for (int i = 0; i < nb_neurone_couche_1; i++) {
        liaison.index_de_sortie[i] = UNDEFINED_INT;
    }

    return liaison;
}

Architecture_Neurone Creer_Architecture(int nombre_couches,
                                        int *neurones_par_couche,
                                        int *fonctions_activation)
{
    Architecture_Neurone arch;

    arch.nombre_couche_neurone = nombre_couches;
    arch.couche_neurone = malloc(sizeof(Couche_Neurone) * nombre_couches);

    for (int i = 0; i < nombre_couches; i++) {
        int nb_entrees;
        if (i == 0) {
            nb_entrees = neurones_par_couche[0];   // nombre de features
        } else {
            nb_entrees = neurones_par_couche[i - 1];  // neurones couche précédente
        }
        arch.couche_neurone[i] =
            Creer_Couche_Neurone(neurones_par_couche[i],
                                 nb_entrees,
                                 fonctions_activation[i]);
    }

    arch.nombre_liaisons = nombre_couches - 1;
    arch.laisons_couche =
        malloc(sizeof(Liaisons_Couche_Neurone) * arch.nombre_liaisons);

    for (int i = 0; i < arch.nombre_liaisons; i++) {
        arch.laisons_couche[i] =
            Creer_Liaison_Couche(neurones_par_couche[i],
                                 neurones_par_couche[i + 1]);
    }

    return arch;
}

//supprimer
void Supprimer_Neurone(Neurone *n)
{
    if (n == NULL) return;

    free(n->data.entrees);
    free(n->data.poid_entrees);

    n->data.entrees = NULL;
    n->data.poid_entrees = NULL;
    n->data.nombre_entrees = 0;
}

void Supprimer_Couche_Neurone(Couche_Neurone *couche)
{
    if (couche == NULL) return;

    for (int i = 0; i < couche->nombre_neurone; i++) {
        Supprimer_Neurone(&couche->liste_neurone[i]);
    }

    free(couche->liste_neurone);
    couche->liste_neurone = NULL;
    couche->nombre_neurone = 0;
}

void Supprimer_Liaison_Couche(Liaisons_Couche_Neurone *liaison)
{
    if (liaison == NULL) return;

    free(liaison->index_de_sortie);
    liaison->index_de_sortie = NULL;

    liaison->nombre_neurone_couche_1 = 0;
    liaison->nombre_neurone_couche_2 = 0;
}

void Supprimer_Architecture(Architecture_Neurone *arch)
{
    if (arch == NULL) return;

    for (int i = 0; i < arch->nombre_liaisons; i++) {
        Supprimer_Liaison_Couche(&arch->laisons_couche[i]);
    }

    free(arch->laisons_couche);
    arch->laisons_couche = NULL;
    arch->nombre_liaisons = 0;

    for (int i = 0; i < arch->nombre_couche_neurone; i++) {
        Supprimer_Couche_Neurone(&arch->couche_neurone[i]);
    }

    free(arch->couche_neurone);
    arch->couche_neurone = NULL;
    arch->nombre_couche_neurone = 0;
}

//operations neurones
float Appliquer_Fonction_Activation(Neurone *n)
{
    if (n == NULL) return 0.0f;

    // Calcul de la somme pondérée
    float somme = 0.0f;
    for (int i = 0; i < n->data.nombre_entrees; i++) {
        somme += n->data.entrees[i] * n->data.poid_entrees[i];
    }
    somme += n->data.biais;

    // Choix de la fonction d’activation selon index
    switch(n->data.fonction_activation_index) {
        case 0: // marche
            return Fonction_marche(somme);
        case 1: // affine
            return Fonction_affine(somme, 1.0, 0.0); // coeff=1, biais=0
        case 2: // ReLU
            return Fonction_ReLU(somme, 0.0, 1.0); // coeff inférieur=0, supérieur=1
        case 3: // sigmoid
            return Fonction_sigmoid(somme);
        case 4: // tanh
            return Fonction_hyperbolique(somme);
        default:
            return somme; // pas d’activation
    }
}

float* Propager_Couche(Couche_Neurone *couche, float *entrees)
{
    if (couche == NULL || entrees == NULL) return NULL;

    float *sorties = malloc(sizeof(float) * couche->nombre_neurone);

    for (int i = 0; i < couche->nombre_neurone; i++) {
        Neurone *n = &couche->liste_neurone[i];

        // Copier les entrées dans le neurone
        for (int j = 0; j < n->data.nombre_entrees; j++) {
            n->data.entrees[j] = entrees[j];
        }

        // Calculer la sortie
        sorties[i] = Appliquer_Fonction_Activation(n);
    }

    return sorties;
}

float** Propager_Architecture(Architecture_Neurone *arch, float *entrees_initiales) {
    float **sorties_par_couche = malloc(sizeof(float*) * arch->nombre_couche_neurone);

    for (int i = 0; i < arch->nombre_couche_neurone; i++) {
        float *entrees_couche;
        if (i == 0) {
            entrees_couche = entrees_initiales;
        } else {
            int nb_entrees = arch->couche_neurone[i].liste_neurone[0].data.nombre_entrees;
            entrees_couche = malloc(sizeof(float) * nb_entrees);
            for (int j = 0; j < nb_entrees; j++) {
                entrees_couche[j] = sorties_par_couche[i-1][j];
            }
        }

        sorties_par_couche[i] = Propager_Couche(&arch->couche_neurone[i], entrees_couche);

        if (i != 0) free(entrees_couche);
    }

    return sorties_par_couche;
}

//logique fichier
void Sauvegarder_Architecture(const Architecture_Neurone *arch, const char *filename)
{
    if (arch == NULL) return;

    FILE *f = fopen(filename, "wb");
    if (!f) {
        perror("Erreur ouverture fichier");
        return;
    }

    // 1️⃣ Nombre de couches
    fwrite(&arch->nombre_couche_neurone, sizeof(int), 1, f);

    // 2️⃣ Pour chaque couche
    for (int i = 0; i < arch->nombre_couche_neurone; i++) {
        Couche_Neurone *c = &arch->couche_neurone[i];
        fwrite(&c->nombre_neurone, sizeof(int), 1, f);

        for (int j = 0; j < c->nombre_neurone; j++) {
            Neurone *n = &c->liste_neurone[j];
            fwrite(&n->data.fonction_activation_index, sizeof(int), 1, f);
            fwrite(&n->data.nombre_entrees, sizeof(int), 1, f);
            fwrite(&n->data.biais, sizeof(float), 1, f);

            // poids et entrees (entrees peuvent être initialisées à 0)
            fwrite(n->data.poid_entrees, sizeof(float), n->data.nombre_entrees, f);
        }
    }

    // 3️⃣ Nombre de liaisons
    fwrite(&arch->nombre_liaisons, sizeof(int), 1, f);

    // 4️⃣ Liaisons
    for (int i = 0; i < arch->nombre_liaisons; i++) {
        Liaisons_Couche_Neurone *l = &arch->laisons_couche[i];
        fwrite(&l->nombre_neurone_couche_1, sizeof(int), 1, f);
        fwrite(&l->nombre_neurone_couche_2, sizeof(int), 1, f);
        fwrite(l->index_de_sortie, sizeof(int), l->nombre_neurone_couche_1, f);
    }

    fclose(f);
    printf("Architecture sauvegardée dans %s\n", filename);
}

Architecture_Neurone Charger_Architecture(const char *filename)
{
    Architecture_Neurone arch;
    arch.couche_neurone = NULL;
    arch.laisons_couche = NULL;
    arch.nombre_couche_neurone = 0;
    arch.nombre_liaisons = 0;

    FILE *f = fopen(filename, "rb");
    if (!f) {
        perror("Erreur ouverture fichier");
        return arch;
    }

    // 1️⃣ Nombre de couches
    fread(&arch.nombre_couche_neurone, sizeof(int), 1, f);
    arch.couche_neurone = malloc(sizeof(Couche_Neurone) * arch.nombre_couche_neurone);

    // 2️⃣ Pour chaque couche
    for (int i = 0; i < arch.nombre_couche_neurone; i++) {
        Couche_Neurone *c = &arch.couche_neurone[i];
        fread(&c->nombre_neurone, sizeof(int), 1, f);
        c->liste_neurone = malloc(sizeof(Neurone) * c->nombre_neurone);

        for (int j = 0; j < c->nombre_neurone; j++) {
            Neurone *n = &c->liste_neurone[j];
            fread(&n->data.fonction_activation_index, sizeof(int), 1, f);
            fread(&n->data.nombre_entrees, sizeof(int), 1, f);
            fread(&n->data.biais, sizeof(float), 1, f);

            n->data.entrees = malloc(sizeof(float) * n->data.nombre_entrees);
            n->data.poid_entrees = malloc(sizeof(float) * n->data.nombre_entrees);

            // poids
            fread(n->data.poid_entrees, sizeof(float), n->data.nombre_entrees, f);

            // initialisation des entrées à 0
            for (int k = 0; k < n->data.nombre_entrees; k++)
                n->data.entrees[k] = 0.0f;
        }
    }

    // 3️⃣ Nombre de liaisons
    fread(&arch.nombre_liaisons, sizeof(int), 1, f);
    arch.laisons_couche = malloc(sizeof(Liaisons_Couche_Neurone) * arch.nombre_liaisons);

    // 4️⃣ Liaisons
    for (int i = 0; i < arch.nombre_liaisons; i++) {
        Liaisons_Couche_Neurone *l = &arch.laisons_couche[i];
        fread(&l->nombre_neurone_couche_1, sizeof(int), 1, f);
        fread(&l->nombre_neurone_couche_2, sizeof(int), 1, f);
        l->index_de_sortie = malloc(sizeof(int) * l->nombre_neurone_couche_1);
        fread(l->index_de_sortie, sizeof(int), l->nombre_neurone_couche_1, f);
    }

    fclose(f);
    printf("Architecture chargée depuis %s\n", filename);
    return arch;
}

//initialisation
float rand_float(float min, float max)
{
    return min + ((float)rand() / (float)RAND_MAX) * (max - min);
}

void Initialiser_Neurone(Neurone *n, float poids_min, float poids_max, float biais_min, float biais_max)
{
    if (n == NULL) return;

    for (int i = 0; i < n->data.nombre_entrees; i++)
        n->data.poid_entrees[i] = rand_float(poids_min, poids_max);

    n->data.biais = rand_float(biais_min, biais_max);
}

void Initialiser_Couche(Couche_Neurone *couche, float poids_min, float poids_max, float biais_min, float biais_max)
{
    if (couche == NULL) return;

    for (int i = 0; i < couche->nombre_neurone; i++)
        Initialiser_Neurone(&couche->liste_neurone[i], poids_min, poids_max, biais_min, biais_max);
}

void Initialiser_Architecture(Architecture_Neurone *arch, float poids_min, float poids_max, float biais_min, float biais_max)
{
    if (arch == NULL) return;

    // Initialisation des couches
    for (int i = 0; i < arch->nombre_couche_neurone; i++)
        Initialiser_Couche(&arch->couche_neurone[i], poids_min, poids_max, biais_min, biais_max);
}

//entrainement
float Calculer_Delta(Neurone *n, float erreur_sortie) {
    float somme = 0.0f;
    for(int i=0;i<n->data.nombre_entrees;i++) somme += n->data.entrees[i]*n->data.poid_entrees[i];

    switch(n->data.fonction_activation_index){
        case 0: return erreur_sortie * Derivee_Marche();
        case 1: return erreur_sortie * Derivee_Affine();
        case 2: return erreur_sortie * Derivee_ReLU(somme);
        case 3: return erreur_sortie * Derivee_Sigmoid(Appliquer_Fonction_Activation(n));
        case 4: return erreur_sortie * Derivee_Tanh(Appliquer_Fonction_Activation(n));
        default: return erreur_sortie;
    }
}

void Entrainer_Architecture(Architecture_Neurone *arch,
                            float **entrees,
                            float **sorties_desirees,
                            int nb_exemples,
                            int epochs,
                            float lr)
{
    if (arch == NULL) return;

    int nb_couches = arch->nombre_couche_neurone;

    for (int ep = 0; ep < epochs; ep++) {

        for (int ex = 0; ex < nb_exemples; ex++) {

            // ===== 1️⃣ Propagation avant =====
            float **sorties_par_couche = malloc(sizeof(float*) * nb_couches);
            for (int c = 0; c < nb_couches; c++) {
                int nb_entrees_couche = (c == 0)
                    ? arch->couche_neurone[c].liste_neurone[0].data.nombre_entrees
                    : arch->couche_neurone[c-1].nombre_neurone;

                float *entrees_couche = malloc(sizeof(float) * nb_entrees_couche);

                if (c == 0) {
                    for (int i = 0; i < nb_entrees_couche; i++)
                        entrees_couche[i] = entrees[ex][i];
                } else {
                    for (int i = 0; i < nb_entrees_couche; i++)
                        entrees_couche[i] = sorties_par_couche[c-1][i];
                }

                sorties_par_couche[c] =
                    Propager_Couche(&arch->couche_neurone[c], entrees_couche);

                free(entrees_couche);
            }

            // ===== 2️⃣ Calcul du delta =====
            float **delta = malloc(sizeof(float*) * nb_couches);
            for (int c = 0; c < nb_couches; c++)
                delta[c] = malloc(sizeof(float) * arch->couche_neurone[c].nombre_neurone);

            // Couche de sortie
            int last = nb_couches - 1;
            for (int n = 0; n < arch->couche_neurone[last].nombre_neurone; n++) {
                float y = sorties_par_couche[last][n];
                delta[last][n] = (sorties_desirees[ex][n] - y) * Derivee_Sigmoid(y);
            }

            // Couches cachées (backprop)
            for (int c = nb_couches - 2; c >= 0; c--) {
                for (int n = 0; n < arch->couche_neurone[c].nombre_neurone; n++) {
                    float somme = 0.0f;
                    for (int k = 0; k < arch->couche_neurone[c+1].nombre_neurone; k++) {
                        somme += delta[c+1][k] * arch->couche_neurone[c+1].liste_neurone[k].data.poid_entrees[n];
                    }
                    float y = sorties_par_couche[c][n];
                    delta[c][n] = somme * Derivee_ReLU(y); // ou autre fonction activation de couche
                }
            }

            // ===== 3️⃣ Mise à jour des poids =====
            for (int c = 0; c < nb_couches; c++) {
                for (int n = 0; n < arch->couche_neurone[c].nombre_neurone; n++) {
                    Neurone *neur = &arch->couche_neurone[c].liste_neurone[n];

                    for (int w = 0; w < neur->data.nombre_entrees; w++) {
                        float entree;
                        if (c == 0) {
                            entree = entrees[ex][w];
                        } else {
                            entree = sorties_par_couche[c-1][w];
                        }
                        neur->data.poid_entrees[w] += lr * delta[c][n] * entree;
                    }
                    neur->data.biais += lr * delta[c][n];
                }
            }

            // ===== 4️⃣ Libération =====
            for (int c = 0; c < nb_couches; c++)
                free(sorties_par_couche[c]);
            free(sorties_par_couche);

            for (int c = 0; c < nb_couches; c++)
                free(delta[c]);
            free(delta);
        }
    }
}

//mzin

int main() {
    srand((unsigned int)time(NULL));

    // =========================
    // Architecture : 1 -> 16 -> 16 -> 1
    // =========================
    int neurones_par_couche[] = {1, 16, 16, 1};

    // Activation :
    // 2 = ReLU pour couches cachées
    // 3 = Sigmoid pour la sortie (IMPORTANT)
    int fonctions[] = {2, 2, 2, 3};

    Architecture_Neurone arch =
        Creer_Architecture(4, neurones_par_couche, fonctions);

    // Initialisation des poids et biais
    Initialiser_Architecture(&arch,
                             -0.5f, 0.5f,   // poids
                              0.1f, 0.3f);  // biais positifs (ReLU safe)

    // =========================
    // Dataset : x²
    // =========================
    #define NB_DATA 21

    float entrees[NB_DATA][1] = {
        {-1.0f}, {-0.9f}, {-0.8f}, {-0.7f}, {-0.6f},
        {-0.5f}, {-0.4f}, {-0.3f}, {-0.2f}, {-0.1f},
         {0.0f},
         {0.1f}, {0.2f}, {0.3f}, {0.4f}, {0.5f},
         {0.6f}, {0.7f}, {0.8f}, {0.9f}, {1.0f}
    };

    // x² ∈ [0,1] → parfait pour sigmoid
    float sorties_desirees[NB_DATA][1] = {
        {1.00f}, {0.81f}, {0.64f}, {0.49f}, {0.36f},
        {0.25f}, {0.16f}, {0.09f}, {0.04f}, {0.01f},
        {0.00f},
        {0.01f}, {0.04f}, {0.09f}, {0.16f}, {0.25f},
        {0.36f}, {0.49f}, {0.64f}, {0.81f}, {1.00f}
    };

    float *entrees_ptr[NB_DATA];
    float *sorties_ptr[NB_DATA];

    for (int i = 0; i < NB_DATA; i++) {
        entrees_ptr[i] = entrees[i];
        sorties_ptr[i] = sorties_desirees[i];
    }

    // =========================
    // Entraînement
    // =========================
    printf("\n--- Entraînement ---\n");
    Entrainer_Architecture(&arch,
                           entrees_ptr,
                           sorties_ptr,
                           NB_DATA,
                           30000,
                           0.001f);

    // =========================
    // Test après entraînement
    // =========================
    printf("\n--- Test après entraînement ---\n");
    for (int i = 0; i < NB_DATA; i++) {
        float **out = Propager_Architecture(&arch, entrees_ptr[i]);
        float y = out[arch.nombre_couche_neurone - 1][0];

        printf("x = %.2f -> y = %.4f (attendu %.4f)\n",
               entrees[i][0], y, sorties_desirees[i][0]);

        for (int c = 0; c < arch.nombre_couche_neurone; c++)
            free(out[c]);
        free(out);
    }

    // =========================
    // Test utilisateur
    // =========================
    float x;
    printf("\nEntrez un nombre réel x entre -1 et 1 : ");
    scanf("%f", &x);

    float in[1] = { x };

    float **out = Propager_Architecture(&arch, in);
    float y = out[arch.nombre_couche_neurone - 1][0];

    printf("\nRéseau ≈ %.4f\n", y);
    printf("Réel   = %.4f\n", x * x);

    for (int c = 0; c < arch.nombre_couche_neurone; c++)
        free(out[c]);
    free(out);

    Supprimer_Architecture(&arch);
    return 0;
}








double Fonction_marche(double x){
    if (x<0) return 0;
    return 1;
}

double Fonction_affine(double x,double coeff,double biais){
    return coeff*x+biais;
}

double Fonction_ReLU(double x,double coeff_inferieur,double coeff_superieur){
    if (x<0) return coeff_inferieur*x;
    return coeff_superieur*x;
}

double Fonction_sigmoid(double x){
    return 1/(1+exp(-x));
}

double Fonction_hyperbolique(double x){
    return (exp(x)-exp(-x))/(exp(x)+exp(-x));
}
