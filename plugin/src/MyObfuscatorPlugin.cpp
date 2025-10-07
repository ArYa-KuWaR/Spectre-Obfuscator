#include "MyObfuscator.h" // Include our new header
#include "llvm/Passes/PassBuilder.h"

using namespace llvm;

// The central registration function for the entire plugin.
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
                  return false;
                });
          }};
}
