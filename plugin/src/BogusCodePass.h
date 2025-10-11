#pragma once
#include "llvm/IR/PassManager.h"
#include "llvm/IR/Function.h"

struct BogusCodeInsertionPass : public llvm::PassInfoMixin<BogusCodeInsertionPass> {
    llvm::PreservedAnalyses run(llvm::Function &F, llvm::FunctionAnalysisManager &AM);
};
