#include "bin.hpp"
#include <cassert>
#include <iostream>

int Bin::getCapacity() const {
  return capacity;
}

int Bin::getSpaceTaken() const {
  return spaceTaken;
}

int Bin::getNumIncludedItems() const {
  return numIncludedItems;
}

std::vector<Item> Bin::getIncludedItems() const {
  return includedItems;
}

void Bin::removeItem(int index) {
  assert(index >= 0 && index <= includedItems.size());

  Item item = includedItems[index];
  spaceTaken -= item.weight;
  numIncludedItems--;
  includedItems.erase(includedItems.begin() + index);
}

void Bin::addItem(const Item& item) {
  assert(item.weight + spaceTaken < capacity);

  spaceTaken += item.weight;
  includedItems.push_back(item);
  numIncludedItems++;
}

void Bin::print() const {
  std::cout << "Capacity = " << capacity << " Space Taken = " << spaceTaken << "(" << numIncludedItems << " items)\n";
}