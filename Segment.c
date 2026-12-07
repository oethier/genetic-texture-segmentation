/*------------------------------------------------------*/
/* Prog    : Segment.c                                  */
/* Auteur  : Olivier Ethier                             */
/* Date    : 16 decembre 2026                           */
/* version :                                            */ 
/* langage : C                                          */
/* labo    : DIRO                                       */
/*------------------------------------------------------*/

/*------------------------------------------------*/
/* FICHIERS INCLUS -------------------------------*/
/*------------------------------------------------*/
#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "FonctionDemo.h"
#include "ImageProcessing.c"
#include "GeneticOptimizer.c"

/*------------------------------------------------*/
/* DEFINITIONS -----------------------------------*/      
/*------------------------------------------------*/

#define NAME_IMG_OUT "segmentation" 
#define POPULATION_SIZE 100 
#define MAX_GENERATIONS 100 
#define CROSSOVER_RATE 1.0 
#define MUTATION_RATE 1.0

/*------------------------------------------------*/
/* PROGRAMME PRINCIPAL   -------------------------*/                     
/*------------------------------------------------*/
int main(int argc, char *argv[])
{
    int i;
    int window_length;
    int feature_type;
    int feature_count;
    int length,width;
    float alpha;

    float** img;  /* image a segmenter */
    float** img_tags;  /* image segmentee */
    float*** img_features;  /* img features */
    float* solution;  /* img features */

    if(argc<2){
        printf("Usage :\n\t TpIFT6150-4-A image_a_segmenter\n\n");
        return 0;
    }
    printf("Entrez le type de features (0 pour moments et 1 pour rayons spectraux): ");
    scanf("%d",&feature_type);
    if (feature_type==0)
        {printf("Entrez la taille de la fenetre (un seul cote, doit etre impair): ");
        scanf("%d",&window_length);}
    else if (feature_type==1)
        {printf("Entrez la taille de la fenetre (un seul cote, doit etre une puissance de 2): ");
        scanf("%d",&window_length);}
    printf("Entrez le nombre de features a utiliser (moments ou rayons spectraux): ");
    scanf("%d",&feature_count);
    printf("Entrez le poid relatif de l'agglomeration physique (alpha): ");
    scanf("%f",&alpha);

    /* Ouvrir l'image d'entree */
    img = LoadImagePgm(argv[1], &length, &width);

    img_tags = fmatrix_allocate_2d(length, width);

    /* normalisation pour stabiliser la regression logistique */
    Recal(img, length, width);
    Mult(img, 1.0/255, length, width);

    printf("\n\nCalcul des features de l'image...");
    if (feature_type==0)
        img_features = ComputeImageStatistics(img, length, width, window_length, feature_count);
    else if (feature_type==1)
        img_features = ComputeImageSpectralTextures(img, length, width, window_length, feature_count);

    printf("\n\nOptimisation en cours via algorithme genetique...");
    solution = GeneticOptimization(POPULATION_SIZE,MAX_GENERATIONS,CROSSOVER_RATE,MUTATION_RATE,img_features, feature_count, alpha, length, width);

    printf("\n\nImportance relative de chaque <<feature>>:\n");
    for (i=0;i<feature_count;i++) printf("\t%.2f", solution[i]);
    printf("\nBiais: %.2f", solution[feature_count]);

    printf("\n\nCalcul du champ d'etiquettes depuis la meilleure solution...");
    GetImageTags(img_tags, img_features, solution, feature_count, length, width);

    /* Sauvegarde du champ d'etiquettes */
    Recal(img_tags,length,width);
    SaveImagePgm(NAME_IMG_OUT, img_tags, length, width);

    /* Liberation de memoire */
    free_fmatrix_2d(img);
    free_fmatrix_2d(img_tags);
    free_fmatrix_3d(img_features);
    free_fmatrix_1d(solution);

    /* Affichage du champ d'etiquettes */
    system("display segmentation.pgm&"); 

    /*retour sans probleme*/ 
    printf("\n C'est fini... \n\n\n");
    return 0; 	 

}