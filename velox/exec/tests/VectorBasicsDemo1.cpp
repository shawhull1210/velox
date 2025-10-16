#include <iostream>
#include "velox/type/Type.h"
#include "velox/vector/FlatVector.h"
using namespace facebook::velox;

int main() {
  std::cout << "=== Velox Vector Basics Demo ===" << std::endl;
  memory::MemoryManager::initialize({});
  auto pool = memory::memoryManager()->addLeafPool();
  std::cout << "Memory pool created" << std::endl;
  auto intVector = std::dynamic_pointer_cast<FlatVector<int32_t>>(
      BaseVector::create(INTEGER(), 5, pool.get()));
  std::cout << "Created INTEGER vector of size 5" << std::endl;
  for (int i = 0; i < 5; i++) {
    intVector->set(i, i * 100);
  }
  std::cout << "\nVector contents:" << std::endl;
  for (int i = 0; i < intVector->size(); i++) {
    std::cout << "Index " << i << ": " << intVector->valueAt(i) << std::endl;
  }

  std::cout << "\n--- String Vector ---" << std::endl;
  auto strVector = std::dynamic_pointer_cast<FlatVector<StringView>>(
      BaseVector::create(VARCHAR(), 3, pool.get()));
  strVector->set(0, StringView("Hello"));
  strVector->set(1, StringView("Velox"));
  strVector->set(2, StringView("World"));
  std::cout << "\nString vector contents:" << std::endl;
  for (int i = 0; i < strVector->size(); i++) {
    std::cout << "Index " << i << ": " << strVector->valueAt(i) << std::endl;
  }

  std::cout << "\n--- Vector will NULLs ---" << std::endl;
  auto nullableVector = std::dynamic_pointer_cast<FlatVector<int32_t>>(
      BaseVector::create(INTEGER(), 5, pool.get()));
  for (int i = 0; i < 5; i++) {
    nullableVector->set(i, i * 10);
  }
  nullableVector->setNull(1, true);
  nullableVector->setNull(3, true);
  std::cout << "Vector with NULLs:" << std::endl;
  for (int i = 0; i < nullableVector->size(); i++) {
    if (nullableVector->isNullAt(i)) {
      std::cout << " Index " << i << ": NULL " << nullableVector->valueAt(i)
                << std::endl;
    } else {
      std::cout << " Index " << i << ": " << nullableVector->valueAt(i)
                << std::endl;
    }
  }
  std::cout << "\n=== Demo completed successfully! ===" << std::endl;
  return 0;
}
