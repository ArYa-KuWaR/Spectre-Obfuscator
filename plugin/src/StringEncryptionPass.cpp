#include "MyObfuscator.h"
#include "llvm/IR/Module.h"
#include "llvm/IR/Function.h"
#include "llvm/IR/GlobalVariable.h"
#include "llvm/IR/IRBuilder.h"
#include "llvm/IR/Constants.h"
#include "llvm/IR/Type.h"
#include "llvm/IR/DerivedTypes.h"
#include "llvm/IR/Intrinsics.h"
#include "llvm/Support/raw_ostream.h"
#include <vector>

using namespace llvm;

const unsigned char XOR_KEY = 0xAB;

// Helper function definitions (now outside the class)
static Function* createDecryptorFunction(Module &M) {
    LLVMContext &Ctx = M.getContext();
    Type *voidTy = Type::getVoidTy(Ctx);
    Type *charPtrTy = PointerType::getUnqual(Type::getInt8Ty(Ctx));
    Type *intTy = Type::getInt32Ty(Ctx);
    FunctionType *funcTy = FunctionType::get(voidTy, {charPtrTy, intTy}, false);
    Function *func = Function::Create(funcTy, Function::PrivateLinkage, "decryptString", &M);
    func->setUnnamedAddr(GlobalValue::UnnamedAddr::Global);
    BasicBlock *entry = BasicBlock::Create(Ctx, "entry", func);
    IRBuilder<> builder(entry);
    Function::arg_iterator args = func->arg_begin();
    Value *strPtr = args++; strPtr->setName("str");
    Value *len = args++; len->setName("len");
    BasicBlock *loopHeader = BasicBlock::Create(Ctx, "loop.header", func);
    BasicBlock *loopBody = BasicBlock::Create(Ctx, "loop.body", func);
    BasicBlock *loopEnd = BasicBlock::Create(Ctx, "loop.end", func);
    builder.CreateBr(loopHeader);
    builder.SetInsertPoint(loopHeader);
    PHINode *iv = builder.CreatePHI(intTy, 2, "i");
    iv->addIncoming(ConstantInt::get(intTy, 0), entry);
    Value *cond = builder.CreateICmpSLT(iv, len, "cond");
    builder.CreateCondBr(cond, loopBody, loopEnd);
    builder.SetInsertPoint(loopBody);
    Value *charAddr = builder.CreateGEP(Type::getInt8Ty(Ctx), strPtr, iv, "char.addr");
    Value *charVal = builder.CreateLoad(Type::getInt8Ty(Ctx), charAddr, "char.val");
    Value *xoredVal = builder.CreateXor(charVal, ConstantInt::get(Type::getInt8Ty(Ctx), XOR_KEY));
    builder.CreateStore(xoredVal, charAddr);
    Value *next_iv = builder.CreateAdd(iv, ConstantInt::get(intTy, 1), "next.i");
    iv->addIncoming(next_iv, loopBody);
    builder.CreateBr(loopHeader);
    builder.SetInsertPoint(loopEnd);
    builder.CreateRetVoid();
    return func;
}

static void encryptAndReplace(GlobalVariable *GV, Function *decryptorFunc) {
    LLVMContext &Ctx = GV->getContext();
    ConstantDataArray *CDA = cast<ConstantDataArray>(GV->getInitializer());
    StringRef originalStr = CDA->getAsString();
    unsigned int len = originalStr.size();
    std::vector<char> encrypted;
    for (char c : originalStr) {
      encrypted.push_back(c ^ XOR_KEY);
    }
    Constant *encryptedConst = ConstantDataArray::get(Ctx, ArrayRef<char>(encrypted));
    GlobalVariable *newGV = new GlobalVariable(*GV->getParent(), encryptedConst->getType(), true, GlobalValue::PrivateLinkage, encryptedConst, GV->getName() + "_encrypted");
    newGV->setUnnamedAddr(GlobalValue::UnnamedAddr::Global);
    std::vector<Instruction*> usesToReplace;
    for (User *U : GV->users()) {
        if (Instruction *I = dyn_cast<Instruction>(U)) {
            usesToReplace.push_back(I);
        } else if (ConstantExpr *CE = dyn_cast<ConstantExpr>(U)) {
            for (User *CE_U : CE->users()) {
                if (Instruction *I = dyn_cast<Instruction>(CE_U)) {
                    usesToReplace.push_back(I);
                }
            }
        }
    }
    for (Instruction *I : usesToReplace) {
        IRBuilder<> builder(I);
        AllocaInst *alloca = builder.CreateAlloca(newGV->getInitializer()->getType());
        builder.CreateMemCpy(alloca, MaybeAlign(), newGV, MaybeAlign(), CDA->getType()->getArrayNumElements());
        Value *strPtr = builder.CreateBitCast(alloca, PointerType::getUnqual(Type::getInt8Ty(Ctx)));
        builder.CreateCall(decryptorFunc, {strPtr, ConstantInt::get(Type::getInt32Ty(Ctx), len)});
        I->replaceUsesOfWith(GV, alloca);
    }
    if (!GV->use_empty()) {
        GV->replaceAllUsesWith(ConstantExpr::getBitCast(newGV, GV->getType()));
    }
    GV->eraseFromParent();
}

static bool isConstantString(GlobalVariable &GV) {
    if (!GV.isConstant() || !GV.hasInitializer() || GV.hasSection()) return false;
    ConstantDataArray *CDA = dyn_cast<ConstantDataArray>(GV.getInitializer());
    return CDA && CDA->isString();
}

// The 'run' method implementation for the StringEncryptionPass class
PreservedAnalyses StringEncryptionPass::run(Module &M, ModuleAnalysisManager &AM) {
  bool modified = false;
  Function *decryptorFunc = createDecryptorFunction(M);
  std::vector<GlobalVariable*> stringGlobals;
  for (GlobalVariable &GV : M.globals()) {
    if (isConstantString(GV)) {
      stringGlobals.push_back(&GV);
    }
  }
  if (stringGlobals.empty()) {
    return PreservedAnalyses::all();
  }
  for (GlobalVariable *GV : stringGlobals) {
    encryptAndReplace(GV, decryptorFunc);
    modified = true;
  }
  return modified ? PreservedAnalyses::none() : PreservedAnalyses::all();
}
