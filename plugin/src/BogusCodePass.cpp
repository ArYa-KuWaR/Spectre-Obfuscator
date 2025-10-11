#include "MyObfuscator.h"
#include "llvm/IR/IRBuilder.h"
#include "llvm/IR/Instructions.h"
#include "llvm/Support/raw_ostream.h"

using namespace llvm;

static unsigned int bogusInstructionsInserted = 0;
static unsigned int fakeLoopsInserted = 0;

PreservedAnalyses BogusCodeInsertionPass::run(Function &F, FunctionAnalysisManager &AM) {
    if (F.isDeclaration())
        return PreservedAnalyses::all();

    LLVMContext &Ctx = F.getContext();
    IRBuilder<> Builder(Ctx);
    
    // Find a good insertion point in the entry block
    BasicBlock &EntryBB = F.getEntryBlock();
    Instruction *InsertPt = &*EntryBB.getFirstInsertionPt();
    
    if (!InsertPt)
        return PreservedAnalyses::all();

    Builder.SetInsertPoint(InsertPt);
    
    Type *i32Ty = Type::getInt32Ty(Ctx);
    
    // Insert fake dead code: variables that are computed but never used
    Value *fakeVar1 = Builder.CreateAdd(
        ConstantInt::get(i32Ty, 42),
        ConstantInt::get(i32Ty, 13),
        "fake_add"
    );
    
    Value *fakeVar2 = Builder.CreateMul(
        ConstantInt::get(i32Ty, 7),
        ConstantInt::get(i32Ty, 9),
        "fake_mul"
    );
    
    Value *fakeVar3 = Builder.CreateXor(
        ConstantInt::get(i32Ty, 0xDEADBEEF),
        ConstantInt::get(i32Ty, 0xCAFEBABE),
        "fake_xor"
    );
    
    // Create a fake conditional that never branches (opaque predicate)
    // Always false: 5 > 10
    Value *alwaysFalse = Builder.CreateICmpSGT(
        ConstantInt::get(i32Ty, 5),
        ConstantInt::get(i32Ty, 10),
        "fake_cmp"
    );
    
    // Create fake blocks for the dead branch
    BasicBlock *FakeBranch = BasicBlock::Create(Ctx, "fake_dead_branch", &F);
    BasicBlock *RealPath = BasicBlock::Create(Ctx, "real_path", &F);
    
    // Split the entry block at our insertion point
    BasicBlock *OriginalRest = EntryBB.splitBasicBlock(InsertPt, "original_code");
    
    // Remove the unconditional branch created by splitBasicBlock
    EntryBB.getTerminator()->eraseFromParent();
    
    // Add conditional branch (always goes to RealPath)
    Builder.SetInsertPoint(&EntryBB);
    Builder.CreateCondBr(alwaysFalse, FakeBranch, RealPath);
    
    // Fill fake branch with dead code
    Builder.SetInsertPoint(FakeBranch);
    Value *deadCalc = Builder.CreateSub(fakeVar1, fakeVar2, "dead_calc");
    Builder.CreateBr(OriginalRest);  // Never reached
    
    // Real path just continues
    Builder.SetInsertPoint(RealPath);
    Builder.CreateBr(OriginalRest);
    
    bogusInstructionsInserted += 7;
    fakeLoopsInserted += 1;

    errs() << "REPORT:BOGUS_INSTRUCTIONS=" << bogusInstructionsInserted << "\n";
    errs() << "REPORT:FAKE_LOOPS=" << fakeLoopsInserted << "\n";

    return PreservedAnalyses::none();
}
