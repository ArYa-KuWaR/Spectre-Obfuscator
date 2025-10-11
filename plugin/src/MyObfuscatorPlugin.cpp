#include "MyObfuscator.h"
#include "llvm/Passes/PassBuilder.h"

using namespace llvm;

extern "C" LLVM_ATTRIBUTE_WEAK ::llvm::PassPluginLibraryInfo
llvmGetPassPluginInfo() {
  return {LLVM_PLUGIN_API_VERSION, "MyObfuscator", "v0.1",
          [](PassBuilder &PB) {
            PB.registerPipelineParsingCallback(
                [](StringRef Name, ModulePassManager &MPM,
                   ArrayRef<PassBuilder::PipelineElement>) {
                  if (Name == "str-encrypt") {
                    MPM.addPass(StringEncryptionPass());
                    return true;
                  }
                  if (Name == "bcf") {
                    MPM.addPass(createModuleToFunctionPassAdaptor(BCFPass()));
                    return true;
                  }
                  if (Name == "bogus-code") {
                    MPM.addPass(createModuleToFunctionPassAdaptor(BogusCodeInsertionPass()));
                    return true;
                  }
                  return false;
                });
          }};
}
