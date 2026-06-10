#ifndef __data_structures_bin_hpp__
#define __data_structures_bin_hpp__

#include "instance.hpp"

class Bin {
private:
  int capacity;
  int spaceTaken;
  std::vector<Item> includedItems;
  int numIncludedItems;

public:
  Bin(int capacity) : capacity(capacity) {
    spaceTaken = 0;
    numIncludedItems = 0;
    includedItems = std::vector<Item>();
  }

  int getCapacity() const;
  int getSpaceTaken() const;
  int getNumIncludedItems() const;
  std::vector<Item> getIncludedItems() const;
  void removeItem(int idx);
  void addItem(const Item& item);
  void print() const;
};

#endif