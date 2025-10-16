// MyStringLengthFunctionDemo4.cpp
#include <iostream>
#include <memory>
#include <unordered_map>
#include <vector>

#include "velox/expression/Expr.h"
#include "velox/functions/Macros.h"
#include "velox/functions/Registerer.h"
#include "velox/parse/Expressions.h"
#include "velox/parse/ExpressionsParser.h"
#include "velox/parse/TypeResolver.h"
#include "velox/type/Type.h"
#include "velox/vector/BaseVector.h"
#include "velox/vector/FlatVector.h"
using namespace facebook::velox;
using namespace facebook::velox::exec;
using namespace facebook::velox::core;

// -----------------------------
// Step 1: UTF-8-safe function
// -----------------------------
template <typename T>
struct MyStringLengthFunction {
  VELOX_DEFINE_FUNCTION_TYPES(T);

  FOLLY_ALWAYS_INLINE bool call(int64_t& result, const arg_type<Varchar>& input)
      const {
    if (input.data() == nullptr) {
      result = 0;
      return true;
    }

    const unsigned char* s =
        reinterpret_cast<const unsigned char*>(input.data());
    size_t len = input.size();
    int64_t count = 0;

    // Count UTF-8 code points
    for (size_t i = 0; i < len; ++i) {
      if ((s[i] & 0xC0) != 0x80) {
        ++count;
      }
    }

    result = count;
    return true;
  }
};

// -----------------------------
// Step 2: Register the function
// -----------------------------
void registerMyStringLengthFunction() {
  facebook::velox::registerFunction<MyStringLengthFunction, int64_t, Varchar>(
      {"my_string_length"});
}

core::TypedExprPtr parseExpression(
    const std::string& text,
    const RowTypePtr& rowType,
    core::ExecCtx* execCtx) {
  parse::ParseOptions options;
  auto untyped = parse::parseExpr(text, options);
  return core::Expressions::inferTypes(untyped, rowType, execCtx->pool());
}
std::unique_ptr<exec::ExprSet> compileExpression(
    const std::string& expr,
    const RowTypePtr& rowType,
    core::ExecCtx* execCtx) {
  std::vector<core::TypedExprPtr> expressions = {
      parseExpression(expr, rowType, execCtx)};
  return std::make_unique<exec::ExprSet>(std::move(expressions), execCtx);
}

/// Evaluate an expression on one batch of data.
VectorPtr evaluate(
    exec::ExprSet& exprSet,
    const RowVectorPtr& input,
    core::ExecCtx* execCtx) {
  exec::EvalCtx context(execCtx, &exprSet, input.get());

  SelectivityVector rows(input->size());
  std::vector<VectorPtr> result(1);
  exprSet.eval(rows, context, result);
  return result[0];
}

// -----------------------------
// Step 3: Demo main
// -----------------------------
int main() {
  std::cout << "=== MyStringLength Function Demo (UTF-8 character count) ==="
            << std::endl;

  // Initialize memory
  memory::MemoryManager::initialize({});
  auto pool = memory::memoryManager()->addLeafPool();
  // Initialize type resolver - this is crucial!
  parse::registerTypeResolver();
  std::shared_ptr<folly::Executor> executor_{
      std::make_shared<folly::CPUThreadPoolExecutor>(
          std::thread::hardware_concurrency())};
  std::shared_ptr<core::QueryCtx> queryCtx_{
      core::QueryCtx::create(executor_.get())};
  std::unique_ptr<core::ExecCtx> execCtx_{
      std::make_unique<core::ExecCtx>(pool.get(), queryCtx_.get())};

  // Register UDF
  registerMyStringLengthFunction();
  std::cout << "Function registered." << std::endl;

  // Build input vector
  constexpr int32_t size = 5;
  auto inputVec = std::dynamic_pointer_cast<FlatVector<StringView>>(
      BaseVector::create(VARCHAR(), size, pool.get()));

  inputVec->set(0, StringView("hello"));
  inputVec->set(1, StringView("world"));
  inputVec->set(2, StringView("velox"));
  inputVec->set(3, StringView("C++"));
  inputVec->set(4, StringView("😊")); // emoji

  std::cout << "Input vector:" << std::endl;
  for (int i = 0; i < inputVec->size(); ++i) {
    if (inputVec->isNullAt(i)) {
      std::cout << "  [" << i << "] = NULL" << std::endl;
    } else {
      std::string_view s(
          reinterpret_cast<const char*>(inputVec->valueAt(i).data()),
          inputVec->valueAt(i).size());
      std::cout << "  [" << i << "] = " << s << std::endl;
    }
  }

  // Create RowVector
  auto rowType = ROW({"col0"}, {VARCHAR()});
  auto rowVector = std::make_shared<RowVector>(
      pool.get(),
      rowType,
      nullptr,
      inputVec->size(),
      std::vector<VectorPtr>{inputVec});

  auto exprSet =
      compileExpression("my_string_length(col0)", rowType, execCtx_.get());
  std::cout << exprSet->toString(false) << std::endl;
  auto c = evaluate(*exprSet, rowVector, execCtx_.get());
  std::cout << c->toString(0, c->size()) << std::endl;
  return 0;
}
