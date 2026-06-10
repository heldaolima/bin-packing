#include "ffd.hpp"
#include <algorithm>
#include <iostream>

// First fit decreasing (FFD) 
Solution FFD::run(const Instance& instance) {
  std::vector<Item> items = instance.getItems();

  // Sort items in decreasing order
  sort(items.begin(), items.end(), [](const Item& a, const Item& b) {
    return a.weight > b.weight;
  });

  std::vector<Bin> bins;
  for (Item item : items) {
    bool inserted = false;
    for (int j = 0; j < bins.size(); j++) {
      if (bins[j].getSpaceTaken() + item.weight <= bins[j].getCapacity()) {
        bins[j].addItem(item);
        inserted = true;
        // Breaks the internal bin loop
        break;
      }
    }

    if (!inserted) {
      Bin newBin(instance.getBinCapacity());
      newBin.addItem(item);
      bins.push_back(newBin);
    }
  }

  return Solution(instance.getBinCapacity(), bins);
}