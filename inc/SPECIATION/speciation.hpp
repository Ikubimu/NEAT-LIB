#pragma once

#include "../GENOME/genome.hpp"
#include "crossover.hpp"

#define C1 1.0
#define C2 1.0
#define C3 0.4

struct specie
{
    double avg_fitness = 0, avg_adjfitness = 0, sum_fitness = 0;
    uint32_t offspring = 0;
    std::vector<uint32_t> members;
    uint32_t best = 0; // id del miembro con mas fitness
};

class speciation
{
    public:
    speciation(uint32_t num_population, uint32_t num_outputs, uint32_t num_inputs, uint32_t target);
    std::vector<genome> *population;
    uint32_t num_population;
    void set_species(std::vector<genome> *old_population);
    std::vector<specie> species;
    void set_adj_fitness();
    void set_new_population(std::vector<genome> *new_population);

    private:
    double threshold;
    double adj_threshold;
    uint32_t num_outputs, num_inputs;
    uint32_t target;
    double calculate_distance(genome* pivot, genome* ptr);
    double calculate_adj_fitness(uint32_t ind_id, uint32_t specie_id);
    void rating_offspring_population(std::vector<genome> *new_population);
    void rand_offspring_population(std::vector<genome> *new_population);
    void set_new_threshold();
    void ensure_best_offspring();
};

double calculate_mean(std::vector<double> *v);