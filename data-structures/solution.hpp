#ifndef __data_structures_solution_hpp__
#define __data_structures_solution_hpp__

#include "bin.hpp"

class Solution {
private:
  std::vector<Bin> bins;
  int capacity;
  int numBins;

public:
  Solution(int capacity) {
    bins = std::vector<Bin>();
    numBins = 0;
    this->capacity = capacity;
  }

  Solution(int capacity, std::vector<Bin>& bins): bins(bins) {
    this->capacity = capacity;
    this->numBins = bins.size();
  }

  const std::vector<Bin>& getBins() const;
  double fitness() const;
  int getNumBins() const;
  void addBin(const Bin& bin);
  void print() const;
  void removeEmptyBins();
};

#endif