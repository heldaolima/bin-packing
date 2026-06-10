#ifndef __ils_hpp__
#define __ils_hpp__

#include "data-structures/solution.hpp"
#include <random>

class ILS {
public:
  ILS();
  // Executa o ILS até que `timeLimitSeconds` de tempo de parede tenha sido
  // consumido. Retorna a melhor solução encontrada.
  Solution run(const Instance& instance, double timeLimitSeconds) const;
private:
  mutable std::mt19937 rng;
  Solution perturb(const Instance& instance, const Solution& solution, int k) const;
  Solution localSearch(const Instance& instance, const Solution& solution) const;
  double fitness(const std::vector<Bin>& bins, int capacity) const;
};

#endif