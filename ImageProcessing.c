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

 void ComputeMoments(float* vec, float* moments, int vec_lgth, int n_moments)
 {
  int n, i;
  float sum;
  float mean;

  for (n=1;n<n_moments+1;n++)
  {
    sum=0.0;
    if (n==1)
    {
      // compute mean
      for (i=0;i<vec_lgth;i++)
        sum += vec[i];
      mean = sum/vec_lgth;
    }
    else
    {
      // compute centered moment n
      for (i=0;i<vec_lgth;i++)
        sum += pow(vec[i] - mean, n);
    }
    moments[n-1] = sum/vec_lgth;
  }
 }

  //----------------------------------------------------------*/
/* Compute image features based on centered moments          */
/*----------------------------------------------------------*/
float*** ComputeImageStatistics(float** img,int lgth, int wdth, int window_length, int n_moments)
{ 
  // window_length should be odd
  if (window_length <= 0 || window_length % 2 == 0){
    printf("\nSvp entrez une taille de fenetre impaire.");
    return NULL;}

  int i,j,m,n,k,l;
  int window_size = window_length*window_length;
  float* vec;
  float* moments;
  float*** img_features;

  vec = fmatrix_allocate_1d(window_size);
  moments = fmatrix_allocate_1d(n_moments);
  img_features = fmatrix_allocate_3d(lgth, wdth, n_moments);

  for (i=0;i<lgth;i++) for (j=0;j<wdth;j++)
  {
    for (m=0;m<window_length;m++) for (n=0;n<window_length;n++)
    {
      // periodic boundaries
      k = (((i - window_length/2 + m) % lgth) + lgth) % lgth;
      l = (((j - window_length/2 + n) % wdth) + wdth) % wdth;
      vec[m*window_length + n] = img[k][l];
    }
    ComputeMoments(vec, moments, window_size, n_moments);

    for (k=0;k<n_moments;k++)
    {
      img_features[i][j][k] = moments[k];
    }
  }

  free_fmatrix_1d(vec);
  free_fmatrix_1d(moments);


  return img_features;
}