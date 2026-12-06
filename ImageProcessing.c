/*------------------------------------------------------*/
/* Prog    : ImageProcessing.c                          */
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

/*------------------------------------------------*/
/* DEFINITIONS -----------------------------------*/      
/*------------------------------------------------*/



/*------------------------------------------------*/
/* FONCTIONS -------------------------------------*/                     
/*------------------------------------------------*/
/*----------------------------------------------------------*/
/*  Alloue de la memoire pour une matrice 3d de float       */
/*----------------------------------------------------------*/
float*** fmatrix_allocate_3d(int vsize,int hsize, int csize)
 {
  int i, j;
  float*** matrix;
  float** rowptr;
  float* data;

  if (vsize <= 0 || hsize <= 0 || csize <= 0)
    return NULL;

  matrix=(float*** )malloc(sizeof(float**)*vsize);
  if (matrix==NULL)
   {
    printf("probleme d'allocation memoire");
    return NULL;
   }

  rowptr=(float**)malloc(sizeof(float*)*vsize*hsize);
  if (rowptr==NULL)
   {
    printf("probleme d'allocation memoire");
    free(matrix);
    return NULL;
   }

  data=(float*)malloc(sizeof(float)*vsize*hsize*csize);
  if (data==NULL)
   {
    printf("probleme d'allocation memoire");
    free(rowptr);
    free(matrix);
    return NULL;
   }

  for(i=0;i<vsize;i++)
   {
    matrix[i]=rowptr+i*hsize;
    for(j=0;j<hsize;j++)
      matrix[i][j]=data+(i*hsize+j)*csize;
   }

  return matrix;
 }

 //----------------------------------------------------------*/
/* Libere la memoire de la matrice 3d de float              */
/*----------------------------------------------------------*/
void free_fmatrix_3d(float*** pmat)
 { 
  if (pmat==NULL)
    return;

  if (pmat[0]!=NULL)
   {
    if (pmat[0][0]!=NULL)
      free(pmat[0][0]);
    free(pmat[0]);
   }
  free(pmat);
 }