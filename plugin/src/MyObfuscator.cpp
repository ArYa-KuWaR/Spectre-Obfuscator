// llvm-project/llvm/lib/Transforms/MyObfuscator/MyObfuscator.cpp
#include "llvm/IR/Function.h"
#include "llvm/Pass.h"
#include "llvm/Support/raw_ostream.h"

using namespace llvm;

namespace {
struct MyFirstPass : public FunctionPass {
  static char ID;
  MyFirstPass() : FunctionPass(ID) {}

  bool runOnFunction(Function &F) override {
    errs() << "Obfuscator Pass Visiting Function: ";
    errs().write_escaped(F.getName()) << '\n';
    return false; // We don't modify the code, so return false.
  }
};
}

char MyFirstPass::ID = 0;
static RegisterPass<MyFirstPass> X("myfirstpass", "My First Obfuscator Pass",
                             false /* Only looks at CFG */,
                             false /* Is not analysis pass */);
