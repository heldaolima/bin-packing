#include "ils.hpp"
#include "generative/ffd.hpp"
#include <cmath>
#include <cassert>
#include <algorithm>
#include <chrono>

ILS::ILS() : rng(std::random_device{}()) {}

Solution ILS::run(const Instance& instance, double timeLimitSeconds) const {
  const int cap = instance.getBinCapacity();
  const auto start = std::chrono::steady_clock::now();

  Solution best = FFD::run(instance);
  best = localSearch(instance, best);

  int numBins = best.getNumBins();
  int k = std::max(2, (int)std::round(0.10 * numBins));  // ~10% dos bins

  // O laço roda enquanto houver orçamento de tempo. A cada iteração k é
  // reajustado para ~10% do número de bins da melhor solução corrente.
  while (true) {
    auto elapsed = std::chrono::duration<double>(
        std::chrono::steady_clock::now() - start).count();
    if (elapsed >= timeLimitSeconds) break;

    // perturb exige 0 < k < numBins; quando a solução fica minúscula não há o
    // que perturbar e podemos parar.
    if (best.getNumBins() < 3) break;
    k = std::max(2, (int)std::round(0.10 * best.getNumBins()));

    Solution current = perturb(instance, best, k);
    current = localSearch(instance, current);

    if (current.getNumBins() <= best.getNumBins() &&
        fitness(current.getBins(), cap) > fitness(best.getBins(), cap)) {
      best = current;
    }
  }

  return best;
}

Solution ILS::localSearch(const Instance& instance, const Solution& solution) const {
  std::vector<Bin> bins = solution.getBins();
  int capacity = instance.getBinCapacity();
  bool improved = true;

  while (improved) {
    improved = false;
    double fitnessBefore = fitness(bins, capacity);

    for (int i = 0; i < bins.size() && !improved; i++) {
      std::vector<Item> itensBinI = bins[i].getIncludedItems();
      for (int item_idx = 0; item_idx < itensBinI.size() && !improved; item_idx++) {
        for (int j = 0; j < bins.size(); j++) {
          if (i == j) continue;
          if (bins[j].getSpaceTaken() + itensBinI[item_idx].weight > bins[j].getCapacity())
            continue;

          std::vector<Bin> binsCopy = bins;
          binsCopy[i].removeItem(item_idx);
          binsCopy[j].addItem(itensBinI[item_idx]);

          if (fitness(binsCopy, capacity) > fitnessBefore) {
            bins = binsCopy;
            improved = true;
            break;  // recomeça a varredura do zero
          }
        }
      }
    }
  }

  Solution result(capacity, bins);
  result.removeEmptyBins();

  return result;
}

Solution ILS::perturb(const Instance& instance, const Solution& solution, int k) const {
  assert(k > 0 && k < solution.getNumBins());

  std::vector<Bin> bins = solution.getBins();
  std::vector<Item> itemsNowOutside;

  // Destruição aleatória: damos preferência aos bins menos preenchidos, mas
  // escolhemos os k bins a destruir de forma aleatória dentro de um conjunto
  // de candidatos (os menos cheios), em vez de sempre pegar os k primeiros.
  sort(bins.begin(), bins.end(), [](const Bin& a, const Bin& b) {
    return a.getSpaceTaken() < b.getSpaceTaken();
  });

  int candidateCount = std::min<int>(bins.size(), std::max(k + 1, 3 * k));
  std::vector<int> candidates(candidateCount);
  for (int i = 0; i < candidateCount; i++) candidates[i] = i;
  std::shuffle(candidates.begin(), candidates.end(), rng);

  std::vector<int> toRemove(candidates.begin(), candidates.begin() + k);
  // Remove em ordem decrescente de índice para não invalidar os demais.
  sort(toRemove.begin(), toRemove.end(), std::greater<int>());

  for (int idx : toRemove) {
    for (const Item item : bins[idx].getIncludedItems())
      itemsNowOutside.push_back(item);
    bins.erase(bins.begin() + idx);
  }

  // Reinserção aleatorizada: ordenamos por peso (FFD) mas embaralhamos os
  // itens de peso igual, e inserimos cada item num bin viável escolhido
  // aleatoriamente em vez de sempre no primeiro que couber.
  std::shuffle(itemsNowOutside.begin(), itemsNowOutside.end(), rng);
  std::stable_sort(itemsNowOutside.begin(), itemsNowOutside.end(), [](const Item& a, const Item& b) {
    return a.weight > b.weight;
  });

  for (const Item item: itemsNowOutside) {
    std::vector<int> feasible;
    for (int j = 0; j < bins.size(); j++) {
      if (bins[j].getSpaceTaken() + item.weight <= bins[j].getCapacity())
        feasible.push_back(j);
    }

    if (!feasible.empty()) {
      std::uniform_int_distribution<int> dist(0, feasible.size() - 1);
      bins[feasible[dist(rng)]].addItem(item);
    } else {
      Bin newBin(instance.getBinCapacity());
      newBin.addItem(item);
      bins.push_back(newBin);
    }
  }

  return Solution(instance.getBinCapacity(), bins);
}

double ILS::fitness(const std::vector<Bin> &bins, int capacity) const {
  int numBins = bins.size();
  double sum = 0.0;
  for (const Bin bin : bins) {
    sum += std::pow(static_cast<double>(bin.getSpaceTaken()) / capacity, 2);
  }

  return sum / numBins;
}