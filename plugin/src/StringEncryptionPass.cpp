// FINAL WORKING VERSION - Handles global pointer variables correctly
#include "MyObfuscator.h"
#include "llvm/IR/Module.h"
#include "llvm/IR/Function.h"
#include "llvm/IR/GlobalVariable.h"
#include "llvm/IR/IRBuilder.h"
#include "llvm/IR/Constants.h"
#include "llvm/IR/Type.h"
#include "llvm/IR/DerivedTypes.h"
#include "llvm/IR/Instructions.h"
#include "llvm/IR/DataLayout.h"
#include "llvm/Support/raw_ostream.h"
#include "llvm/ADT/SmallVector.h"
#include "llvm/Passes/PassBuilder.h"
#include "llvm/Passes/PassPlugin.h"
#include <vector>
#include <map>

using namespace llvm;

static const uint8_t XOR_KEY = 0xAB;

static Function *createDecryptorFunction(Module &M) {
  LLVMContext &Ctx = M.getContext();
  Type *voidTy = Type::getVoidTy(Ctx);
  Type *i8PtrTy = PointerType::getUnqual(Type::getInt8Ty(Ctx));
  Type *i32Ty = Type::getInt32Ty(Ctx);
  FunctionType *FT = FunctionType::get(voidTy, {i8PtrTy, i32Ty}, false);
  Function *F = Function::Create(FT, Function::InternalLinkage, "decryptString", &M);
  F->setUnnamedAddr(GlobalValue::UnnamedAddr::Global);

  BasicBlock *entry = BasicBlock::Create(Ctx, "entry", F);
  IRBuilder<> B(entry);

  auto argIt = F->arg_begin();
  Value *ptr = argIt++;
  ptr->setName("ptr");
  Value *len = argIt++;
  len->setName("len");

  BasicBlock *loopCond = BasicBlock::Create(Ctx, "loop.cond", F);
  BasicBlock *loopBody = BasicBlock::Create(Ctx, "loop.body", F);
  BasicBlock *loopEnd = BasicBlock::Create(Ctx, "loop.end", F);

  B.CreateBr(loopCond);

  B.SetInsertPoint(loopCond);
  PHINode *iv = B.CreatePHI(Type::getInt32Ty(Ctx), 2, "i");
  iv->addIncoming(ConstantInt::get(Type::getInt32Ty(Ctx), 0), entry);
  Value *cmp = B.CreateICmpSLT(iv, len, "cmp");
  B.CreateCondBr(cmp, loopBody, loopEnd);

  B.SetInsertPoint(loopBody);
  Value *idx = iv;
  Value *gep = B.CreateInBoundsGEP(Type::getInt8Ty(Ctx), ptr, idx, "ch.addr");
  LoadInst *li = B.CreateLoad(Type::getInt8Ty(Ctx), gep, "ch.load");
  Value *x = B.CreateXor(li, ConstantInt::get(Type::getInt8Ty(Ctx), XOR_KEY), "xored");
  B.CreateStore(x, gep);
  Value *next = B.CreateAdd(iv, ConstantInt::get(Type::getInt32Ty(Ctx), 1), "next");
  iv->addIncoming(next, loopBody);
  B.CreateBr(loopCond);

  B.SetInsertPoint(loopEnd);
  B.CreateRetVoid();

  return F;
}

static bool isConstantString(GlobalVariable &GV) {
  if (!GV.isConstant() || !GV.hasInitializer() || GV.hasSection())
    return false;
  if (auto *CDA = dyn_cast<ConstantDataArray>(GV.getInitializer()))
    return CDA->isString();
  return false;
}

static void appendToGlobalCtors(Module &M, Function *F, int Priority) {
  LLVMContext &Ctx = M.getContext();
  
  StructType *ctorStructTy = StructType::get(
      Type::getInt32Ty(Ctx),
      PointerType::getUnqual(FunctionType::get(Type::getVoidTy(Ctx), false)),
      PointerType::getUnqual(Type::getInt8Ty(Ctx)));

  Constant *newCtor = ConstantStruct::get(
      ctorStructTy,
      ConstantInt::get(Type::getInt32Ty(Ctx), Priority),
      F,
      ConstantPointerNull::get(PointerType::getUnqual(Type::getInt8Ty(Ctx))));

  GlobalVariable *GV = M.getGlobalVariable("llvm.global_ctors");
  
  if (GV) {
    if (ConstantArray *CA = dyn_cast<ConstantArray>(GV->getInitializer())) {
      std::vector<Constant *> ctors;
      for (unsigned i = 0; i < CA->getNumOperands(); ++i) {
        ctors.push_back(CA->getOperand(i));
      }
      ctors.push_back(newCtor);
      
      Constant *newArr = ConstantArray::get(ArrayType::get(ctorStructTy, ctors.size()), ctors);
      
      GlobalVariable *newGV = new GlobalVariable(
          M, newArr->getType(), false, GlobalValue::AppendingLinkage, newArr, "");
      GV->replaceAllUsesWith(newGV);
      newGV->takeName(GV);
      GV->eraseFromParent();
    }
  } else {
    Constant *ctorArr = ConstantArray::get(ArrayType::get(ctorStructTy, 1), {newCtor});
    new GlobalVariable(M, ctorArr->getType(), false, GlobalValue::AppendingLinkage,
                      ctorArr, "llvm.global_ctors");
  }
}

PreservedAnalyses StringEncryptionPass::run(Module &M, ModuleAnalysisManager &AM) {
    SmallVector<GlobalVariable *, 8> StrGVs;
    for (GlobalVariable &GV : M.globals()) {
      if (isConstantString(GV))
        StrGVs.push_back(&GV);
    }
    if (StrGVs.empty())
      return PreservedAnalyses::all();

    Function *decryptor = createDecryptorFunction(M);
    unsigned int encryptedCount = 0;
    LLVMContext &Ctx = M.getContext();

    struct DecryptInfo {
      GlobalVariable *decGV;
      uint32_t strLen;
      Type *arrTy;
    };
    std::vector<DecryptInfo> decryptList;

    for (GlobalVariable *GV : StrGVs) {
      ConstantDataArray *CDA = cast<ConstantDataArray>(GV->getInitializer());
      std::string orig = CDA->getAsString().str();
      
      uint64_t fullLen = orig.size();
      uint64_t strLen = fullLen > 0 && orig[fullLen - 1] == '\0' ? fullLen - 1 : fullLen;

      std::vector<uint8_t> enc;
      enc.reserve(fullLen);
      for (unsigned i = 0; i < strLen; ++i)
        enc.push_back(static_cast<uint8_t>(orig[i]) ^ XOR_KEY);
      enc.push_back(0);

      Constant *encConst = ConstantDataArray::get(Ctx, ArrayRef<uint8_t>(enc.data(), enc.size()));
      
      GlobalVariable *decGV = new GlobalVariable(
          M, encConst->getType(), false, GlobalValue::PrivateLinkage, encConst,
          GV->getName() + ".dec");
      decGV->setUnnamedAddr(GlobalValue::UnnamedAddr::Global);
      if (GV->getAlign())
        decGV->setAlignment(*GV->getAlign());

      decryptList.push_back({decGV, static_cast<uint32_t>(strLen), encConst->getType()});

      // Create a GEP constant to point to the start of the array
      Constant *zero = ConstantInt::get(Type::getInt64Ty(Ctx), 0);
      Constant *gepIndices[] = {zero, zero};
      Constant *decGVPtr = ConstantExpr::getInBoundsGetElementPtr(
          encConst->getType(), decGV, gepIndices);

      // Replace all uses of the original string
      SmallVector<std::pair<User*, Use*>, 8> usesToReplace;
      for (Use &U : GV->uses()) {
        usesToReplace.push_back({U.getUser(), &U});
      }

      for (auto [user, use] : usesToReplace) {
        if (auto *otherGV = dyn_cast<GlobalVariable>(user)) {
          // This is a global pointer variable that points to this string
          // Update its initializer to point to our decrypted string
          if (otherGV->hasInitializer() && otherGV->getInitializer() == GV) {
            otherGV->setInitializer(decGVPtr);
          }
        } else if (Instruction *I = dyn_cast<Instruction>(user)) {
          IRBuilder<> B(I);
          Value *zero64 = ConstantInt::get(Type::getInt64Ty(Ctx), 0);
          Value *gep = B.CreateInBoundsGEP(encConst->getType(), decGV, {zero64, zero64});
          use->set(gep);
        } else if (ConstantExpr *CE = dyn_cast<ConstantExpr>(user)) {
          // Replace ConstantExpr with our new GEP
          CE->replaceAllUsesWith(decGVPtr);
        }
      }

      GV->eraseFromParent();
      ++encryptedCount;
    }

    if (!decryptList.empty()) {
      FunctionType *ctorFT = FunctionType::get(Type::getVoidTy(Ctx), false);
      Function *ctorFunc = Function::Create(ctorFT, GlobalValue::InternalLinkage, 
                                            "string_decryptor_init", &M);
      
      BasicBlock *entry = BasicBlock::Create(Ctx, "entry", ctorFunc);
      IRBuilder<> B(entry);

      for (const auto &info : decryptList) {
        Value *zero = ConstantInt::get(Type::getInt64Ty(Ctx), 0);
        Value *ptr = B.CreateInBoundsGEP(info.arrTy, info.decGV, {zero, zero});
        Value *ptr_i8 = B.CreateBitCast(ptr, PointerType::getUnqual(Type::getInt8Ty(Ctx)));
        Value *lenVal = ConstantInt::get(Type::getInt32Ty(Ctx), info.strLen);
        B.CreateCall(decryptor, {ptr_i8, lenVal});
      }

      B.CreateRetVoid();

      appendToGlobalCtors(M, ctorFunc, 65535);
    }

    if (encryptedCount > 0) {
      errs() << "REPORT:STRINGS_ENCRYPTED=" << encryptedCount << "\n";
    }

    return PreservedAnalyses::none();
}
