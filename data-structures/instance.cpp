#include "instance.hpp"
#include <cassert>
#include <fstream>
#include <iostream>

int Instance::getBinCapacity() const {
  return binCapacity;
}

int Instance::getQntItems() const {
  return qntItems;
}

const std::vector<Item>& Instance::getItems() const {
  return items;
}

const Item Instance::getItem(int index) const {
  assert(index > 0 && index < binCapacity);
  return items[index];
}

void Instance::print() const {
  std::cout << "Qnt items = " << qntItems << " | Bin capacity = " << binCapacity << "\n";
  std::cout << "Items:\n";
  for (const Item item : items) {
    std::cout << item.weight << " ";
  }
  std::cout << "\n";
}

Instance* Instance::fromFile(const std::string& path) {
  std::ifstream file(path);
  if (!file.is_open()) {
    std::cerr << "ERRO: incapaz de ler o arquivo " << path << "\n";
    exit(1);
  }

  int qntItems, binCapacity;

  file >> qntItems >> binCapacity;
  std::vector<Item> items(qntItems);
  for (int i = 0 ; i < qntItems; i++) {
    int weight;
    file >> weight;
    items[i] = {i, weight};
  }

  return new Instance(qntItems, binCapacity, items);
}
