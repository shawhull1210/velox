#include <iostream>
#include "velox/vector/ConstantVector.h"
#include "velox/vector/DictionaryVector.h"
#include "velox/vector/FlatVector.h"

using namespace facebook::velox;

void printVectorInfo(const VectorPtr& vec, const std::string& name) {
  std::cout << "\n=== " << name << " ===" << std::endl;
  std::cout << "Type: " << vec->type()->toString() << std::endl;
  std::cout << "Encoding: " << vec->encoding() << std::endl;
  std::cout << "Size: " << vec->size() << std::endl;
  std::cout << "Values: ";
  for (int i = 0; i < vec->size(); i++) {
    if (vec->isNullAt(i)) {
      std::cout << "NULL ";
    } else {
      std::cout << vec->toString(i) << " ";
    }
  }
  std::cout << std::endl;
}

int main() {
  std::cout << "=== Vector Encoding Demo ===" << std::endl;
  memory::MemoryManager::initialize({});
  auto pool = memory::memoryManager()->addLeafPool();
  auto flatVec = std::dynamic_pointer_cast<FlatVector<int32_t>>(
      BaseVector::create(INTEGER(), 5, pool.get()));
  for (int i = 0; i < 5; i++) {
    flatVec->set(i, i * 10);
  }
  printVectorInfo(flatVec, "FlatVector");

  auto constVec = BaseVector::createConstant(INTEGER(), 42, 5, pool.get());
  printVectorInfo(constVec, "ConstantVector (all values are 42)");

  auto constNull = BaseVector::createNullConstant(INTEGER(), 5, pool.get());
  printVectorInfo(constNull, "ConstantVector (all values are null)");
  return 0;
}
