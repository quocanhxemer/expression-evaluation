#include "moderndbs/codegen/expression.h"
#include "moderndbs/error.h"

using JIT = moderndbs::JIT;
using Expression = moderndbs::Expression;
using ExpressionCompiler = moderndbs::ExpressionCompiler;
using data64_t = moderndbs::data64_t;

/// Evaluate the expresion.
data64_t Expression::evaluate(const data64_t* /*args*/) {
   throw NotImplementedException();
}

/// Build the expression
llvm::Value* Expression::build(llvm::IRBuilder<>& /*builder*/, llvm::Value* /*args*/) {
   throw NotImplementedException();
}

/// Constructor.
ExpressionCompiler::ExpressionCompiler(llvm::orc::ThreadSafeContext& context)
   : context(context), module(std::make_unique<llvm::Module>("meaningful_module_name", *context.getContext())), jit(context), fnPtr(nullptr) {}

/// Compile an expression.
void ExpressionCompiler::compile(Expression& expression, bool verbose) {
   auto& ctx = *context.getContext();

   auto functionType = llvm::FunctionType::get(
      llvm::Type::getInt64Ty(ctx), 
      {
         llvm::PointerType::getUnqual(llvm::Type::getInt64Ty(ctx))
      }, 
      false
   );

   auto func = llvm::cast<llvm::Function>(
      module->getOrInsertFunction("fnPtr", functionType)
      .getCallee()
   );

   llvm::IRBuilder<> startBlock(llvm::BasicBlock::Create(ctx, "start", func));

   llvm::Value* expValue = expression.build(startBlock, &*func->arg_begin());

   startBlock.CreateRet(startBlock.CreateBitCast(
      expValue, 
      startBlock.getInt64Ty()
   ));

   if (verbose) {
      module->print(llvm::errs(), nullptr);
   }

   if (jit.addModule(std::move(module))) {
      return;
   };

   using fn_type = data64_t (*)(data64_t*);
   fnPtr = reinterpret_cast<fn_type>(jit.getPointerToFunction("fnPtr"));
}

/// Compile an expression.
data64_t ExpressionCompiler::run(data64_t* args) {
   return fnPtr(args);
}
