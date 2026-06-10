#include "solution.hpp"
#include <cmath>
#include <iostream>

const std::vector<Bin>& Solution::getBins() const {
  return bins;
}

// Faulkenauer: a solution with empty and full bins (instead of all full bins)
// have a better fitness
double Solution::fitness() const {
  int numBins = bins.size();
  double sum = 0.0;
  for (const Bin bin : bins) {
    sum += std::pow((bin.getSpaceTaken() / capacity), 2);
  }

  return sum / numBins;
}

void Solution::addBin(const Bin& bin) {
  bins.push_back(bin);
  numBins++;
}

void Solution::removeEmptyBins() {
  for (auto it = bins.begin(); it != bins.end(); /* no increment on purpose*/) {
    if (it->getNumIncludedItems() == 0) {
      it = bins.erase(it);
    } else {
      ++it;
    }
  }
}

int Solution::getNumBins() const {
  return numBins;
}

void Solution::print() const {
  std::cout << numBins << " bins: \n";
  for (int i = 0; i < bins.size(); i++) {
    std::cout << "#" << i+1 << ": ";
    bins[i].print();
  }
}