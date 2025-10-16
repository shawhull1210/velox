#include <iostream>
#include "velox/buffer/Buffer.h"
#include "velox/type/Type.h"
#include "velox/vector/ComplexVector.h"
#include "velox/vector/FlatVector.h"

using namespace facebook::velox;

void printDivider(const std::string& title) {
  std::cout << "\n" << std::string(60, '=') << std::endl;
  std::cout << "  " << title << std::endl;
  std::cout << std::string(60, '=') << std::endl;
}

int main() {
  printDivider("Velox Complex Types Demo");

  memory::MemoryManager::initialize({});
  auto pool = memory::memoryManager()->addLeafPool();

  // ============================================
  // 1. ARRAY type example: ARRAY<INTEGER>
  // ============================================
  printDivider("1. ARRAY<INTEGER>");

  // Create base elements vector [1,2,3,4,5,6,7,8,9]
  auto elementsVector = std::dynamic_pointer_cast<FlatVector<int32_t>>(
      BaseVector::create(INTEGER(), 9, pool.get()));

  auto elementsData = elementsVector->mutableRawValues();
  for (int i = 0; i < 9; i++) {
    elementsData[i] = i + 1;
  }

  std::cout << "Base elements: ";
  for (int i = 0; i < 9; i++) {
    std::cout << elementsData[i] << " ";
  }
  std::cout << std::endl;

  // Allocate buffers for offsets and sizes
  auto offsetsBuffer = AlignedBuffer::allocate<vector_size_t>(3, pool.get());
  auto sizesBuffer = AlignedBuffer::allocate<vector_size_t>(3, pool.get());

  auto offsetsPtr = offsetsBuffer->asMutable<vector_size_t>();
  auto sizesPtr = sizesBuffer->asMutable<vector_size_t>();

  // Target: [[1,2,3], [4,5], [6,7,8,9]]
  offsetsPtr[0] = 0; // 1st array starts at index 0
  offsetsPtr[1] = 3; // 2nd array starts at index 3
  offsetsPtr[2] = 5; // 3rd array starts at index 5

  sizesPtr[0] = 3; // 1st array has 3 elements: [1,2,3]
  sizesPtr[1] = 2; // 2nd array has 2 elements: [4,5]
  sizesPtr[2] = 4; // 3rd array has 4 elements: [6,7,8,9]

  auto arrayVector = std::make_shared<ArrayVector>(
      pool.get(),
      ARRAY(INTEGER()),
      nullptr, // no nulls
      3, // 3 arrays
      offsetsBuffer,
      sizesBuffer,
      elementsVector);

  std::cout << "\nArray Vector contents:" << std::endl;
  for (int i = 0; i < arrayVector->size(); i++) {
    std::cout << "  Array[" << i << "]: " << arrayVector->toString(i)
              << std::endl;
  }

  // ============================================
  // 2. ROW type example: ROW(name VARCHAR, age INTEGER)
  // ============================================
  printDivider("2. ROW(name VARCHAR, age INTEGER)");

  // Create name column
  auto nameVector = std::dynamic_pointer_cast<FlatVector<StringView>>(
      BaseVector::create(VARCHAR(), 4, pool.get()));
  nameVector->set(0, StringView("Alice"));
  nameVector->set(1, StringView("Bob"));
  nameVector->set(2, StringView("Charlie"));
  nameVector->set(3, StringView("Diana"));

  // Create age column
  auto ageVector = std::dynamic_pointer_cast<FlatVector<int32_t>>(
      BaseVector::create(INTEGER(), 4, pool.get()));
  auto ageData = ageVector->mutableRawValues();
  ageData[0] = 25;
  ageData[1] = 30;
  ageData[2] = 35;
  ageData[3] = 28;

  // Create ROW Vector
  auto rowType = ROW({"name", "age"}, {VARCHAR(), INTEGER()});
  auto rowVector = std::make_shared<RowVector>(
      pool.get(),
      rowType,
      nullptr, // no nulls
      4, // 4 rows
      std::vector<VectorPtr>{nameVector, ageVector});

  std::cout << "Row Vector contents:" << std::endl;
  for (int i = 0; i < rowVector->size(); i++) {
    std::cout << "  Row[" << i << "]: " << rowVector->toString(i) << std::endl;
  }

  // ============================================
  // 3. MAP type example: MAP<VARCHAR, INTEGER>
  // ============================================
  printDivider("3. MAP<VARCHAR, INTEGER>");

  // Create key vector: ["name", "age", "name", "city", "zip"]
  auto keyVector = std::dynamic_pointer_cast<FlatVector<StringView>>(
      BaseVector::create(VARCHAR(), 5, pool.get()));
  keyVector->set(0, StringView("name"));
  keyVector->set(1, StringView("age"));
  keyVector->set(2, StringView("name"));
  keyVector->set(3, StringView("city"));
  keyVector->set(4, StringView("zip"));

  // Create value vector: [100, 25, 200, 300, 12345]
  auto valueVector = std::dynamic_pointer_cast<FlatVector<int32_t>>(
      BaseVector::create(INTEGER(), 5, pool.get()));
  auto valueData = valueVector->mutableRawValues();
  valueData[0] = 100;
  valueData[1] = 25;
  valueData[2] = 200;
  valueData[3] = 300;
  valueData[4] = 12345;

  // Allocate buffers for map offsets and sizes
  auto mapOffsetsBuffer = AlignedBuffer::allocate<vector_size_t>(2, pool.get());
  auto mapSizesBuffer = AlignedBuffer::allocate<vector_size_t>(2, pool.get());

  auto mapOffsetsPtr = mapOffsetsBuffer->asMutable<vector_size_t>();
  auto mapSizesPtr = mapSizesBuffer->asMutable<vector_size_t>();

  // Target:
  // Map[0]: {name: 100, age: 25}
  // Map[1]: {name: 200, city: 300, zip: 12345}
  mapOffsetsPtr[0] = 0; // 1st map starts at index 0
  mapOffsetsPtr[1] = 2; // 2nd map starts at index 2

  mapSizesPtr[0] = 2; // 1st map has 2 key-value pairs
  mapSizesPtr[1] = 3; // 2nd map has 3 key-value pairs

  auto mapVector = std::make_shared<MapVector>(
      pool.get(),
      MAP(VARCHAR(), INTEGER()),
      nullptr, // no nulls
      2, // 2 maps
      mapOffsetsBuffer,
      mapSizesBuffer,
      keyVector,
      valueVector);

  std::cout << "Map Vector contents:" << std::endl;
  for (int i = 0; i < mapVector->size(); i++) {
    std::cout << "  Map[" << i << "]: " << mapVector->toString(i) << std::endl;
  }

  // ============================================
  // 4. Nested complex types: ARRAY<ROW(x INT, y INT)>
  // ============================================
  printDivider("4. ARRAY<ROW(x INT, y INT)>");

  // Create x column [1, 2, 3, 4, 5]
  auto xVector = std::dynamic_pointer_cast<FlatVector<int32_t>>(
      BaseVector::create(INTEGER(), 5, pool.get()));
  auto xData = xVector->mutableRawValues();
  for (int i = 0; i < 5; i++) {
    xData[i] = i + 1;
  }

  // Create y column [10, 20, 30, 40, 50]
  auto yVector = std::dynamic_pointer_cast<FlatVector<int32_t>>(
      BaseVector::create(INTEGER(), 5, pool.get()));
  auto yData = yVector->mutableRawValues();
  for (int i = 0; i < 5; i++) {
    yData[i] = (i + 1) * 10;
  }

  // Create inner ROW Vector
  auto pointRowType = ROW({"x", "y"}, {INTEGER(), INTEGER()});
  auto pointRowVector = std::make_shared<RowVector>(
      pool.get(),
      pointRowType,
      nullptr,
      5,
      std::vector<VectorPtr>{xVector, yVector});

  // Allocate buffers for nested array
  auto nestedOffsetsBuffer =
      AlignedBuffer::allocate<vector_size_t>(2, pool.get());
  auto nestedSizesBuffer =
      AlignedBuffer::allocate<vector_size_t>(2, pool.get());

  auto nestedOffsetsPtr = nestedOffsetsBuffer->asMutable<vector_size_t>();
  auto nestedSizesPtr = nestedSizesBuffer->asMutable<vector_size_t>();

  // Target: [{x:1, y:10}, {x:2, y:20}, {x:3, y:30}], [{x:4, y:40}, {x:5, y:50}]
  nestedOffsetsPtr[0] = 0;
  nestedOffsetsPtr[1] = 3;

  nestedSizesPtr[0] = 3; // 1st array has 3 ROWs
  nestedSizesPtr[1] = 2; // 2nd array has 2 ROWs

  auto nestedArrayType = ARRAY(pointRowType);
  auto nestedArrayVector = std::make_shared<ArrayVector>(
      pool.get(),
      nestedArrayType,
      nullptr,
      2, // 2 arrays
      nestedOffsetsBuffer,
      nestedSizesBuffer,
      pointRowVector);

  std::cout << "Nested Array Vector contents:" << std::endl;
  for (int i = 0; i < nestedArrayVector->size(); i++) {
    std::cout << "  Array[" << i << "]: " << nestedArrayVector->toString(i)
              << std::endl;
  }

  // ============================================
  // 5. Handling NULL values
  // ============================================
  printDivider("5. NULL value handling");

  // Create elements with some NULL values
  auto elementsWithNull = std::dynamic_pointer_cast<FlatVector<int32_t>>(
      BaseVector::create(INTEGER(), 6, pool.get()));
  auto elementsNullData = elementsWithNull->mutableRawValues();
  for (int i = 0; i < 6; i++) {
    elementsNullData[i] = (i + 1) * 100;
  }
  elementsWithNull->setNull(1, true); // 2nd element is NULL
  elementsWithNull->setNull(4, true); // 5th element is NULL

  // Allocate buffers for array with potential NULLs
  auto nullOffsetsBuffer =
      AlignedBuffer::allocate<vector_size_t>(3, pool.get());
  auto nullSizesBuffer = AlignedBuffer::allocate<vector_size_t>(3, pool.get());

  auto nullOffsetsPtr = nullOffsetsBuffer->asMutable<vector_size_t>();
  auto nullSizesPtr = nullSizesBuffer->asMutable<vector_size_t>();

  nullOffsetsPtr[0] = 0;
  nullOffsetsPtr[1] = 2;
  nullOffsetsPtr[2] = 4;

  nullSizesPtr[0] = 2;
  nullSizesPtr[1] = 2;
  nullSizesPtr[2] = 2;

  auto arrayWithNull = std::make_shared<ArrayVector>(
      pool.get(),
      ARRAY(INTEGER()),
      AlignedBuffer::allocate<bool>(3, pool.get()),
      3,
      nullOffsetsBuffer,
      nullSizesBuffer,
      elementsWithNull);

  // Set 2nd array to NULL (entire array is NULL)
  arrayWithNull->setNull(1, true);

  std::cout << "Array Vector with NULLs:" << std::endl;
  for (int i = 0; i < arrayWithNull->size(); i++) {
    if (arrayWithNull->isNullAt(i)) {
      std::cout << "  Array[" << i << "]: NULL" << std::endl;
    } else {
      std::cout << "  Array[" << i << "]: " << arrayWithNull->toString(i)
                << std::endl;
    }
  }

  printDivider("Demo completed successfully!");

  return 0;
}
