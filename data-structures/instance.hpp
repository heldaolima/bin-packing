#ifndef __data_structures_hpp__
#define __data_structures_hpp__

typedef int Weight;

typedef struct {
  int id;
  Weight weight;
} Item;

#include <vector>
#include <string>

class Instance {
private:
  int binCapacity = 0;
  int qntItems;
  std::vector<Item> items;

public:
  Instance(int qntItems, int binCapacity, std::vector<Item>& items) : 
    qntItems(qntItems), binCapacity(binCapacity), items(items) {}
   
  int getBinCapacity() const;
  int getQntItems() const;
  const std::vector<Item>& getItems() const;
  const Item getItem(int index) const;
  static Instance* fromFile(const std::string& path);
  void print() const;
};

#endif
