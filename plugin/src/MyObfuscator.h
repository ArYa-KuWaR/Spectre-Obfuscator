#pragma once

#include "llvm/IR/PassManager.h"
#include "llvm/Passes/PassPlugin.h"

struct StringEncryptionPass : public llvm::PassInfoMixin<StringEncryptionPass> {
    llvm::PreservedAnalyses run(llvm::Module &M, llvm::ModuleAnalysisManager &AM);
};

struct BCFPass : public llvm::PassInfoMixin<BCFPass> {
    llvm::PreservedAnalyses run(llvm::Function &F, llvm::FunctionAnalysisManager &AM);
};

struct BogusCodeInsertionPass : public llvm::PassInfoMixin<BogusCodeInsertionPass> {
    llvm::PreservedAnalyses run(llvm::Function &F, llvm::FunctionAnalysisManager &AM);
};
