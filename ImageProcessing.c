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

#define N_ANGLES 16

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

float InterpolationBilineaire(float** Mat, float i_exact, float j_exact, int lgth, int wdth)
{
    // from TP4
    int i,j;
    float v_ie_j;
    float v_ie_jp1;
    float v;
    int jp1;

    // cast to int
    i = i_exact; 
    j = j_exact;
    jp1 = MIN(j+1, wdth-1);

    // Interpolation
    v_ie_j = Mat[i][j] + (Mat[MIN(i+1,lgth-1)][j] - Mat[i][j])*(i_exact - i);
    v_ie_jp1 = Mat[i][jp1] + (Mat[MIN(i+1,lgth-1)][jp1] - Mat[i][jp1])*(i_exact - i);
    v = v_ie_j + (v_ie_jp1 - v_ie_j) * (j_exact - j);
    return v;
}


void ComputeSpectralTextures(float** window,float* features,int window_length,int n_radii)
{ 
  int i,j;
  float theta;
  float r;
  float r_max;
  float sum;
  float iexact, jexact;

  float** windowI;
  float** windowM;

  windowI = fmatrix_allocate_2d(window_length,window_length);
  windowM = fmatrix_allocate_2d(window_length,window_length);

  for (i=0;i<window_length;i++) for (j=0;j<window_length;j++){
    windowI[i][j] = 0.0;
    windowM[i][j] = 0.0;
  }
    
  FFTDD(window, windowI, window_length, window_length);
  Mod(windowM, window, windowI, window_length, window_length);
  ReMkeImg(windowM, window_length, window_length);

  // for each radius, we sum the bilinear interpolation over a number of angles
  for (i=0;i<n_radii;i++)
  { 
    // define radius
    if (n_radii==1)
      r=0.0;
    else
      {r_max = (window_length - 1) / 2.0;
      r = i*r_max/(n_radii-1);}
      
    // integrate over all angles
    sum=0.0;
    for (theta=0;theta<2*PI;theta+=2*PI/N_ANGLES)
    {
      iexact = window_length/2 + r*sin(theta);
      jexact = window_length/2 + r*cos(theta);
      sum += InterpolationBilineaire(windowM, iexact, jexact, window_length, window_length);
    }
    features[i] = sum/N_ANGLES;
  }

  free_fmatrix_2d(windowI);
  free_fmatrix_2d(windowM);
}

float*** ComputeImageSpectralTextures(float** img,int lgth, int wdth, int window_length, int n_radii)
{ 
  if (window_length <= 0 || (window_length & (window_length - 1)) != 0)
  {
    printf("\nLa taille de fenetre doit etre une puissance de 2.");
    return NULL;
  }

  int i,j,m,n,k,l;
  float** window;
  float* features;
  float*** img_features;

  window = fmatrix_allocate_2d(window_length, window_length);
  features = fmatrix_allocate_1d(n_radii);
  img_features = fmatrix_allocate_3d(lgth, wdth, n_radii);

  for (i=0;i<lgth;i++) for (j=0;j<wdth;j++)
  {
    for (m=0;m<window_length;m++) for (n=0;n<window_length;n++)
    {
      // periodic boundaries
      k = (((i - window_length/2 + m) % lgth) + lgth) % lgth;
      l = (((j - window_length/2 + n) % wdth) + wdth) % wdth;
      window[m][n] = img[k][l];
    }
    ComputeSpectralTextures(window, features, window_length, n_radii);

    for (k=0;k<n_radii;k++)
    {
      img_features[i][j][k] = features[k];
    }
  }

  free_fmatrix_2d(window);
  free_fmatrix_1d(features);

  return img_features;
}