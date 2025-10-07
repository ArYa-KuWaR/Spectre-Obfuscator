#pragma once // Prevents the file from being included multiple times

#include "llvm/IR/PassManager.h"
#include "llvm/Passes/PassPlugin.h"

// Declare the two pass classes without defining them.
// Notice they are NOT in an anonymous namespace.

struct StringEncryptionPass : public llvm::PassInfoMixin<StringEncryptionPass> {
    llvm::PreservedAnalyses run(llvm::Module &M, llvm::ModuleAnalysisManager &AM);
};

struct BCFPass : public llvm::PassInfoMixin<BCFPass> {
    llvm::PreservedAnalyses run(llvm::Function &F, llvm::FunctionAnalysisManager &AM);
};
