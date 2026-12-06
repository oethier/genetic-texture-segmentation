/*------------------------------------------------------*/
/* Prog    : GeneticOptimizer.c                         */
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
#define INDIVIDUAL_DIM 4
#define NUM_ELITES 10
#define TEMPERATURE 1.0

/*------------------------------------------------*/
/* FONCTIONS -------------------------------------*/                     
/*------------------------------------------------*/
float** InitializeRandomPopulation(int pop_size)
{
    // TODO (gaussian_noise() pop_size times with mean of 1 and std of 1)
}

float EvaluateImageTags(float** image_tags, float*** img_features, int lgth, int wdth)
{   
    float score;
    // TODO: implement Calinski–Harabasz index where clusters as defined in image tags and values in img_features
    // make sure lower is better, use a bounded reciprocal (1 / (1 + CH_idx))

    return score;
}

float EvaluateIndividualFitness(float* individual, float*** img_features, int lgth, int wdth)
{   
    int i,j,k;
    float score;
    float** img_tags;
    float* features;

    img_tags = fmatrix_allocate_2d(lgth, wdth);
    features = fmatrix_allocate_1d(INDIVIDUAL_DIM);

    for (i=0;i<lgth;i++) for (j=0;j<wdth;j++)
    {
        for (k=0;k<INDIVIDUAL_DIM;k++) features[k]=img_features[i][j][k];
        img_tags[i][j] = ProbaRegression(features, individual);
    }

    score = EvaluateImageTags(img_tags, img_features, lgth,wdth);
    return score;
}

float* EvaluatePopulationFitness(float** population,int pop_size, float*** img_features, int lgth, int wdth)
{   
    int i,j;
    float* fitness_scores;
    float* indv;

    fitness_scores = fmatrix_allocate_1d(pop_size);
    indv = fmatrix_allocate_1d(INDIVIDUAL_DIM);

    for (i=0;i<pop_size;i++)
    {   
        for (i=0;i<pop_size;i++) indv[j]=population[i][j];
        fitness_scores[i] = EvaluateIndividualFitness(indv, img_features, lgth, wdth);
    }
    free_fmatrix_1d(indv);
    return fitness_scores;
}

float* GetBest(float** population, float* pop_scores)
{
    // TODO, return best (lower is better) individual according to scores
}

float** GetNBest(float** population,float* pop_scores, int n)
{
    // TODO, return n best (lower is better) individuals according to scores
}
float GetMin(float* values)
{
    // TODO return min value
}
float* SelectIndividual(float** population,float* pop_scores)
{
    // TODO: use compute_prob with TEMPERATURE to get probabilities from scores
    // Then sample with the roulette wheel method
}
void Crossover(float* parent1,float* parent2,float* child1,float* child2)
{
    // TODO for each dimension (param) of each child, select randomly the corresponding param of one of the two parents (with 50 % odds each)
}
void Mutate(float* child, float std)
{
    // TODO: add gaussian noise with mean 0 and std std to each param
}

float* GeneticOptimization(int pop_size,int max_generations,float crossover_rate,float mutation_rate,float*** img_features,int lgth, int wdth)
{   
    /*
    pop_size mus be pair
    */
    int i,j,k;
    float** population;
    float** next_population;
    float** elites;
    float* best_solution;
    float* current_best_solution;
    float* parent1;
    float* parent2;
    float* child1;
    float* child2;
    float* pop_scores;
    float std=1.0;
    float best_score;
    float current_best_score;
    int tolerance=3;
    int tolerance_counter=0;

    population = fmatrix_allocate_2d(pop_size, INDIVIDUAL_DIM);
    next_population = fmatrix_allocate_2d(pop_size, INDIVIDUAL_DIM);
    elites = fmatrix_allocate_2d(NUM_ELITES, INDIVIDUAL_DIM);
    best_solution = fmatrix_allocate_1d(INDIVIDUAL_DIM);
    current_best_solution = fmatrix_allocate_1d(INDIVIDUAL_DIM);
    parent1 = fmatrix_allocate_1d(INDIVIDUAL_DIM);
    parent2 = fmatrix_allocate_1d(INDIVIDUAL_DIM);
    child1 = fmatrix_allocate_1d(INDIVIDUAL_DIM);
    child2 = fmatrix_allocate_1d(INDIVIDUAL_DIM);
    pop_scores = fmatrix_allocate_1d(pop_size);


    population = InitializeRandomPopulation(pop_size);
    pop_scores = EvaluatePopulationFitness(population, pop_size, img_features, lgth, wdth);
    best_solution = GetBest(population, pop_scores);
    best_score = GetMin(pop_scores);

    // loop over generations
    for (k=0;k<max_generations;k++)
    {  
        // put elites in next_population and reset to zero the rest
        elites = GetNBest(population, pop_scores, NUM_ELITES);
        for (i=0;i<pop_size;i++) for (j=0;j<INDIVIDUAL_DIM;j++) 
            if (i < NUM_ELITES) next_population[i][j] = elites[i][j];
            else next_population[i][j] = 0.0;

        // fill the rest of the population
        for (i=NUM_ELITES;i<pop_size;i=i+2)
        {
            parent1 = SelectIndividual(population, pop_scores);
            parent2 = SelectIndividual(population, pop_scores);

            if (randomize() < crossover_rate)
                Crossover(parent1, parent2, child1, child2);
            else
                CopyIndividual(parent1, child1);
                CopyIndividual(parent2, child2);

            Mutate(child1, std);
            Mutate(child2, std);

            // add to next population
            for (j=0;j<INDIVIDUAL_DIM;j++)
            {
                next_population[i][j] = child1[j];
                next_population[i+1][j] = child2[j];
            }
        }

        // transfert to current population
        for (i=0;i<pop_size;i++) for (j=0;j<INDIVIDUAL_DIM;j++)
            population[i][j] = next_population[i][j];

        // compute current best solution and score
        pop_scores = EvaluatePopulationFitness(population, pop_size, img_features, lgth, wdth);
        current_best_solution = GetBest(population, pop_scores);
        current_best_score = GetMin(pop_scores);

        // update best solution and score
        if (current_best_score < best_score)
        {
            best_score = current_best_score;
            best_solution = current_best_solution;
            tolerance_counter = 0;
        }
        else tolerance_counter++;

        // termination condition
        if (tolerance_counter>tolerance) break;
    }

    // free memory
    free_fmatrix_2d(population);
    free_fmatrix_2d(next_population);
    free_fmatrix_2d(elites);
    free_fmatrix_1d(current_best_solution);
    free_fmatrix_1d(parent1);
    free_fmatrix_1d(parent2);
    free_fmatrix_1d(child1);
    free_fmatrix_1d(child2);
    free_fmatrix_1d(pop_scores);

    return best_solution;
}