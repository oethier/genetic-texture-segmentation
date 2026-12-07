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
#define NUM_ELITES 10
#define TEMPERATURE 1.0

/*------------------------------------------------*/
/* FONCTIONS -------------------------------------*/                     
/*------------------------------------------------*/
float signed_gaussian_noise(float mean, float var)
{
    float noise,theta;

    noise=sqrt(-2*var*log(1.0-((float)rand()/RAND_MAX)));
    theta=(float)rand()*1.9175345E-4-PI;
    noise=noise*cos(theta);
    noise+=mean;
    return noise;
}

void BuildImageGrid(float*** img_grid, int lgth, int wdth)
{
    int i,j;

    for (i=0;i<lgth;i++) for (j=0;j<wdth;j++)
    {
        img_grid[i][j][0] = i;
        img_grid[i][j][1] = j;
    }

}
float ProbaRegression(float* features, float* individual, int feature_count)
{
    int k;
    float value=0.0;
    float prob;

    for (k=0;k<feature_count;k++) value+=individual[k]*features[k];
    value+=individual[feature_count];// add bias
    // logistic regression
    prob = 1.0/(1.0+exp(-value));
    if (prob < 0.5)
        return 0;
    else
        return 1;
}

void CopyIndividual(float* source,float* destination,int individual_dim)
{
    int k;

    for (k=0;k<individual_dim;k++) destination[k]=source[k];
}

float** InitializeRandomPopulation(int pop_size,int individual_dim)
{
    int i,j;
    float** population;

    population = fmatrix_allocate_2d(pop_size, individual_dim);

    for (i=0;i<pop_size;i++) for (j=0;j<individual_dim;j++)
        population[i][j] = signed_gaussian_noise(0.0,1.0);

    return population;
}

float CalinskiHarabasz(float** image_tags, float*** img_features, int lgth, int wdth, int feature_count)
{   
    int i,j,k;
    int n=lgth*wdth;
    int count0=0,count1=0,kclusters;
    float score,ch;
    float* global_mean;
    float* mean0;
    float* mean1;
    float between=0.0,within=0.0,diff;

    global_mean = fmatrix_allocate_1d(feature_count);
    mean0 = fmatrix_allocate_1d(feature_count);
    mean1 = fmatrix_allocate_1d(feature_count);

    // initialize all means to zero
    for (k=0;k<feature_count;k++)
    {
        global_mean[k]=0.0;
        mean0[k]=0.0;
        mean1[k]=0.0;
    }

    // compute global and class means
    for (i=0;i<lgth;i++) for (j=0;j<wdth;j++)
    {
        for (k=0;k<feature_count;k++)
        {
            global_mean[k]+=img_features[i][j][k];
            if (image_tags[i][j]==0.0)
            {
                mean0[k]+=img_features[i][j][k];
            }
            else
            {
                mean1[k]+=img_features[i][j][k];
            }
        }
        if (image_tags[i][j]==0.0) count0++;
        else count1++;
    }

    for (k=0;k<feature_count;k++)
    {
        global_mean[k]/=n;
        if (count0>0) mean0[k]/=count0;
        if (count1>0) mean1[k]/=count1;
    }

    // handle case where only one cluster was generated
    kclusters=0;
    if (count0>0) kclusters++;
    if (count1>0) kclusters++;
    if (kclusters<2)
    {
        free_fmatrix_1d(global_mean);
        free_fmatrix_1d(mean0);
        free_fmatrix_1d(mean1);
        return 1.0;
    }

    // compute between-cluster sum of squares BCSS
    for (k=0;k<feature_count;k++)
    {
        if (count0>0)
        {
            diff=mean0[k]-global_mean[k];
            between+=count0*diff*diff;
        }
        if (count1>0)
        {
            diff=mean1[k]-global_mean[k];
            between+=count1*diff*diff;
        }
    }

    // compute within-cluster sum of squares BCSS
    for (i=0;i<lgth;i++) for (j=0;j<wdth;j++)
    {
        for (k=0;k<feature_count;k++)
        {
            if (image_tags[i][j]==0.0)
                diff=img_features[i][j][k]-mean0[k];
            else
                diff=img_features[i][j][k]-mean1[k];
            within+=diff*diff;
        }
    }

    // handle edge case
    if (within<=0.0)
        ch=between>0.0 ? 1.0e30 : 0.0;
    else
        ch=(between/(kclusters-1))/(within/(n-kclusters));

    // compute reciprocal so lower is better, and bound between 0 and 1
    score=1.0/(1.0+ch);
    free_fmatrix_1d(global_mean);
    free_fmatrix_1d(mean0);
    free_fmatrix_1d(mean1);
    return score;
}

void GetImageTags(float** img_tags, float*** img_features, float* individual, int feature_count, int lgth, int wdth)
{   
    int i,j,k;
    float* features;

    features = fmatrix_allocate_1d(feature_count);

    for (i=0;i<lgth;i++) for (j=0;j<wdth;j++)
    {
        for (k=0;k<feature_count;k++) features[k]=img_features[i][j][k];
        img_tags[i][j] = ProbaRegression(features, individual, feature_count);
    }
    free_fmatrix_1d(features);
}

float EvaluateIndividualFitness(float* individual, float*** img_features, float*** img_grid, int feature_count, float alpha, int lgth, int wdth)
{   
    float score_features;
    float score_position;
    float** img_tags;
    
    img_tags = fmatrix_allocate_2d(lgth, wdth);
    
    GetImageTags(img_tags, img_features, individual, feature_count, lgth, wdth);
    score_features = CalinskiHarabasz(img_tags, img_features, lgth, wdth, feature_count);
    score_position = CalinskiHarabasz(img_tags, img_grid, lgth, wdth, 2);

    free_fmatrix_2d(img_tags);
    
    return score_features + alpha*score_position;
}

float* EvaluatePopulationFitness(float** population,int pop_size, float*** img_features, float*** img_grid, int feature_count, float alpha, int lgth, int wdth)
{   
    int i,j;
    float* fitness_scores;
    float* indv;

    fitness_scores = fmatrix_allocate_1d(pop_size);
    indv = fmatrix_allocate_1d(feature_count+1);

    for (i=0;i<pop_size;i++)
    {   
        for (j=0;j<feature_count+1;j++) indv[j]=population[i][j];
        fitness_scores[i] = EvaluateIndividualFitness(indv, img_features, img_grid, feature_count, alpha, lgth, wdth);
    }
    free_fmatrix_1d(indv);
    return fitness_scores;
}

float* GetBest(float** population, float* pop_scores, int pop_size, int individual_dim)
{
    int i,j,best=0;
    float* individual;

    individual = fmatrix_allocate_1d(individual_dim);
    for (i=1;i<pop_size;i++)
        if (pop_scores[i]<pop_scores[best]) best=i;

    for (j=0;j<individual_dim;j++) individual[j]=population[best][j];
    return individual;
}

float** GetNBest(float** population,float* pop_scores, int pop_size, int n, int individual_dim)
{
    int i,j,k,best;
    float** individuals;
    int* used;

    individuals = fmatrix_allocate_2d(n, individual_dim);
    used = (int*)malloc(sizeof(int)*pop_size);

    for (i=0;i<pop_size;i++) used[i]=0;
    for (i=0;i<n;i++)
    {
        best=-1;
        for (j=0;j<pop_size;j++)
            if (!used[j] && (best==-1 || pop_scores[j]<pop_scores[best])) best=j;

        if (best==-1) break;
        used[best]=1;
        for (k=0;k<individual_dim;k++) individuals[i][k]=population[best][k];
    }

    free(used);
    return individuals;
}
float GetMin(float* values, int pop_size)
{
    int i;
    float min;

    min=values[0];
    for (i=1;i<pop_size;i++) if (values[i]<min) min=values[i];
    return min;
}
float* SelectIndividual(float** population,float* pop_scores, int pop_size, int individual_dim)
{
    int i,best;
    float* individual;
    float* probabilities;
    float min,sum,r;

    individual = fmatrix_allocate_1d(individual_dim);
    probabilities = fmatrix_allocate_1d(pop_size);

    min=pop_scores[0];
    for (i=1;i<pop_size;i++) if (pop_scores[i]<min) min=pop_scores[i];

    sum=0.0;
    for (i=0;i<pop_size;i++)
    {
        probabilities[i]=exp(-(pop_scores[i]-min)/TEMPERATURE);
        sum+=probabilities[i];
    }

    r=randomize()*sum;
    sum=0.0;
    best=pop_size-1;
    for (i=0;i<pop_size;i++)
    {
        sum+=probabilities[i];
        if (r<=sum)
        {
            best=i;
            break;
        }
    }

    for (i=0;i<individual_dim;i++) individual[i]=population[best][i];
    free_fmatrix_1d(probabilities);
    return individual;
}
void Crossover(float* parent1,float* parent2,float* child1,float* child2,int individual_dim)
{
    int k;

    for (k=0;k<individual_dim;k++)
    {
        if (randomize()<0.5)
        {
            child1[k]=parent1[k];
            child2[k]=parent2[k];
        }
        else
        {
            child1[k]=parent2[k];
            child2[k]=parent1[k];
        }
    }
}
void Mutate(float* child, float std, int individual_dim)
{
    int k;

    for (k=0;k<individual_dim;k++)
        child[k]+=signed_gaussian_noise(0.0,std);
}

float* GeneticOptimization(int pop_size,int max_generations,float crossover_rate,float mutation_rate,float*** img_features, int feature_count, float alpha, int lgth, int wdth)
{   
    /*
    pop_size mus be pair
    */
    int i,j,k;
    int individual_dim;
    float*** img_grid;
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
    float std=5.0;
    float best_score;
    float current_best_score;
    int tolerance=100;
    int tolerance_counter=0;

    population=NULL;
    elites=NULL;
    best_solution=NULL;
    current_best_solution=NULL;
    parent1=NULL;
    parent2=NULL;
    pop_scores=NULL;

    individual_dim=feature_count+1;
    img_grid = fmatrix_allocate_3d(lgth, wdth, 2);
    next_population = fmatrix_allocate_2d(pop_size, individual_dim);
    child1 = fmatrix_allocate_1d(individual_dim);
    child2 = fmatrix_allocate_1d(individual_dim);

    BuildImageGrid(img_grid, lgth, wdth);
    population = InitializeRandomPopulation(pop_size, individual_dim);
    pop_scores = EvaluatePopulationFitness(population, pop_size, img_features, img_grid, feature_count, alpha, lgth, wdth);
    best_solution = GetBest(population, pop_scores, pop_size, individual_dim);
    best_score = GetMin(pop_scores, pop_size);

    // loop over generations
    for (k=0;k<max_generations;k++)
    {  
        // put elites in next_population and reset to zero the rest
        elites = GetNBest(population, pop_scores, pop_size, NUM_ELITES, individual_dim);
        for (i=0;i<pop_size;i++) for (j=0;j<individual_dim;j++)
            if (i < NUM_ELITES) next_population[i][j] = elites[i][j];
            else next_population[i][j] = 0.0;
        free_fmatrix_2d(elites);
        elites=NULL;

        // fill the rest of the population
        for (i=NUM_ELITES;i<pop_size;i=i+2)
        {
            parent1 = SelectIndividual(population, pop_scores, pop_size, individual_dim);
            parent2 = SelectIndividual(population, pop_scores, pop_size, individual_dim);

            if (randomize() < crossover_rate)
                Crossover(parent1, parent2, child1, child2, individual_dim);
            else
            {
                CopyIndividual(parent1, child1, individual_dim);
                CopyIndividual(parent2, child2, individual_dim);
            }

            if (randomize() < mutation_rate) Mutate(child1, std, individual_dim);
            if (randomize() < mutation_rate) Mutate(child2, std, individual_dim);

            // add to next population
            for (j=0;j<individual_dim;j++)
            {
                next_population[i][j] = child1[j];
                next_population[i+1][j] = child2[j];
            }
            free_fmatrix_1d(parent1);
            free_fmatrix_1d(parent2);
        }

        // transfert to current population
        for (i=0;i<pop_size;i++) for (j=0;j<individual_dim;j++)
            population[i][j] = next_population[i][j];

        // compute current best solution and score
        free_fmatrix_1d(pop_scores);
        pop_scores = EvaluatePopulationFitness(population, pop_size, img_features, img_grid, feature_count, alpha, lgth, wdth);
        current_best_solution = GetBest(population, pop_scores, pop_size, individual_dim);
        current_best_score = GetMin(pop_scores, pop_size);

        // update best solution and score
        if (current_best_score < best_score)
        {
            best_score = current_best_score;
            free_fmatrix_1d(best_solution);
            best_solution = current_best_solution;
            current_best_solution = NULL;
            tolerance_counter = 0;
        }
        else tolerance_counter++;

        printf("\nGeneration %d (tolerance %d), best score: %0.6f", k, tolerance_counter, best_score);

        // termination condition
        if (tolerance_counter>tolerance) {printf("\n\nTolerance atteinte");
            break;}
    }

    // free memory
    free_fmatrix_3d(img_grid);
    free_fmatrix_2d(population);
    free_fmatrix_2d(next_population);
    free_fmatrix_1d(current_best_solution);
    free_fmatrix_1d(child1);
    free_fmatrix_1d(child2);
    free_fmatrix_1d(pop_scores);

    return best_solution;
}