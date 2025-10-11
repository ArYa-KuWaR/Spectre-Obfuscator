#include "MyObfuscator.h"
#include "llvm/IR/Function.h"
#include "llvm/IR/BasicBlock.h"
#include "llvm/IR/Instructions.h"
#include "llvm/IR/IRBuilder.h"
#include "llvm/Transforms/Utils/BasicBlockUtils.h"
#include "llvm/Support/raw_ostream.h"
#include <vector>
#include <cstdlib>

using namespace llvm;

// The 'run' method implementation for the BCFPass class
PreservedAnalyses BCFPass::run(Function &F, FunctionAnalysisManager &AM) {
  if (F.getName() == "decryptString" || F.size() <= 1) {
    return PreservedAnalyses::all();
  }

  int blocksObfuscated = 0; // <-- ADD THIS COUNTER

  std::vector<BasicBlock*> candidates;
  for (BasicBlock &BB : F) {
    if (BB.size() > 1 && BB.getTerminator()->getNumSuccessors() == 1) {
      candidates.push_back(&BB);
    }
  }
  if (candidates.empty()) {
    return PreservedAnalyses::all();
  }
  BasicBlock *originalBlock = candidates[rand() % candidates.size()];
  Instruction *splitPoint = &*std::next(originalBlock->begin(), originalBlock->size() / 2);
  BasicBlock *newBlock = originalBlock->splitBasicBlock(splitPoint, "split");
  LLVMContext &Ctx = F.getContext();
  BasicBlock *bogusBlock = BasicBlock::Create(Ctx, "bogus", &F, newBlock);
  IRBuilder<> predicateBuilder(originalBlock->getTerminator());
  Value *constInt1 = ConstantInt::get(Type::getInt32Ty(Ctx), 7);
  Value *mul = predicateBuilder.CreateMul(constInt1, constInt1);
  Value *add = predicateBuilder.CreateAdd(mul, ConstantInt::get(Type::getInt32Ty(Ctx), 1));
  Value *condition = predicateBuilder.CreateICmpSGT(add, ConstantInt::get(Type::getInt32Ty(Ctx), 0));
  originalBlock->getTerminator()->eraseFromParent();
  predicateBuilder.CreateCondBr(condition, newBlock, bogusBlock);
  IRBuilder<> bogusBuilder(bogusBlock);
  Value* junk1 = bogusBuilder.CreateAdd(ConstantInt::get(Type::getInt32Ty(Ctx), 1), ConstantInt::get(Type::getInt32Ty(Ctx), 1));
  bogusBuilder.CreateSub(junk1, ConstantInt::get(Type::getInt32Ty(Ctx), 1));
  bogusBuilder.CreateBr(newBlock);

  blocksObfuscated++; // <-- INCREMENT THE COUNTER

  errs() << "Applied BCF to function: " << F.getName() << "\n";
  errs() << "REPORT:BCF_BLOCKS_ADDED=" << blocksObfuscated << "\n"; // <-- ADD THIS

  return PreservedAnalyses::none();
}
