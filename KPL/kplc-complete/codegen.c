/* 
 * @copyright (c) 2008, Hedspi, Hanoi University of Technology
 * @author Huu-Duc Nguyen
 * @version 1.0
 */

#include <stdio.h>
#include "reader.h"
#include "codegen.h"  

#define CODE_SIZE 10000
extern SymTab* symtab;

extern Object* readiFunction;
extern Object* readcFunction;
extern Object* writeiProcedure;
extern Object* writecProcedure;
extern Object* writelnProcedure;

CodeBlock* codeBlock;

int computeNestedLevel(Scope* scope) {
  int level = 0;
  Scope* tmp = symtab->currentScope;
  while (tmp != scope) {
    tmp = tmp->outer;
    level ++;
  }
  return level;
}

void genVariableAddress(Object* var) {
  int level = computeNestedLevel(VARIABLE_SCOPE(var));
  int offset = VARIABLE_OFFSET(var);
  genLA(level, offset);
}

void genVariableValue(Object* var) {
  int level = computeNestedLevel(VARIABLE_SCOPE(var));
  int offset = VARIABLE_OFFSET(var);
  genLV(level, offset);
}

void genParameterAddress(Object* param) {
  int level = computeNestedLevel(PARAMETER_SCOPE(param));
  int offset = PARAMETER_OFFSET(param);
  genLA(level, offset);
}

void genParameterValue(Object* param) {
  int level = computeNestedLevel(PARAMETER_SCOPE(param));
  int offset = PARAMETER_OFFSET(param);
  genLV(level, offset);
}

void genReturnValueAddress(Object* func) {
  int level = computeNestedLevel(FUNCTION_SCOPE(func));
  int offset = RETURN_VALUE_OFFSET;
  genLA(level, offset);
}

void genReturnValueValue(Object* func) {
  int level = computeNestedLevel(FUNCTION_SCOPE(func));
  int offset = RETURN_VALUE_OFFSET;
  genLV(level, offset);
}

void genPredefinedProcedureCall(Object* proc) {
  if (proc == writeiProcedure)
    genWRI();
  else if (proc == writecProcedure)
    genWRC();
  else if (proc == writelnProcedure)
    genWLN();
}

void genProcedureCall(Object* proc) {
  int level = computeNestedLevel(proc->procAttrs->scope->outer);
  genCALL(level, proc->procAttrs->codeAddress);
}

void genPredefinedFunctionCall(Object* func) {
  if (func == readiFunction)
    genRI();
  else if (func == readcFunction)
    genRC();
}

void genFunctionCall(Object* func) {
  int level = computeNestedLevel(func->funcAttrs->scope->outer);
  genCALL(level, func->funcAttrs->codeAddress);
}

void genLA(int level, int offset) {
  emitLA(codeBlock, level, offset);
}

void genLV(int level, int offset) {
  emitLV(codeBlock, level, offset);
}

void genLC(WORD constant) {
  emitLC(codeBlock, constant);
}

void genLI(void) {
  emitLI(codeBlock);
}

void genINT(int delta) {
  emitINT(codeBlock,delta);
}

void genDCT(int delta) {
  emitDCT(codeBlock,delta);
}

Instruction* genJ(CodeAddress label) {
  Instruction* inst = codeBlock->code + codeBlock->codeSize;
  emitJ(codeBlock,label);
  return inst;
}

Instruction* genFJ(CodeAddress label) {
  Instruction* inst = codeBlock->code + codeBlock->codeSize;
  emitFJ(codeBlock, label);
  return inst;
}

void genHL(void) {
  emitHL(codeBlock);
}

void genST(void) {
  emitST(codeBlock);
}

void genCALL(int level, CodeAddress label) {
  emitCALL(codeBlock, level, label);
}

void genEP(void) {
  emitEP(codeBlock);
}

void genEF(void) {
  emitEF(codeBlock);
}

void genRC(void) {
  emitRC(codeBlock);
}

void genRI(void) {
  emitRI(codeBlock);
}

void genWRC(void) {
  emitWRC(codeBlock);
}

void genWRI(void) {
  emitWRI(codeBlock);
}

void genWLN(void) {
  emitWLN(codeBlock);
}

void genAD(void) {
  emitAD(codeBlock);
}

void genSB(void) {
  emitSB(codeBlock);
}

void genML(void) {
  emitML(codeBlock);
}

void genDV(void) {
  emitDV(codeBlock);
}

void genNEG(void) {
  emitNEG(codeBlock);
}

void genCV(void) {
  emitCV(codeBlock);
}

void genEQ(void) {
  emitEQ(codeBlock);
}

void genNE(void) {
  emitNE(codeBlock);
}

void genGT(void) {
  emitGT(codeBlock);
}

void genGE(void) {
  emitGE(codeBlock);
}

void genLT(void) {
  emitLT(codeBlock);
}

void genLE(void) {
  emitLE(codeBlock);
}

void updateJ(Instruction* jmp, CodeAddress label) {
  jmp->q = label;
}

void updateFJ(Instruction* jmp, CodeAddress label) {
  jmp->q = label;
}

CodeAddress getCurrentCodeAddress(void) {
  return codeBlock->codeSize;
}

int isPredefinedFunction(Object* func) {
  return ((func == readiFunction) || (func == readcFunction));
}

int isPredefinedProcedure(Object* proc) {
  return ((proc == writeiProcedure) || (proc == writecProcedure) || (proc == writelnProcedure));
}

void initCodeBuffer(void) {
  codeBlock = createCodeBlock(CODE_SIZE);
}

/*
 * Ha ma may ngan xep xuong RV32IM cho RARS.
 *
 * Parser van goi genLA, genAD, genFJ, genCALL, ... nhu cu. Cac ham do ghi
 * lenh trung gian vao codeBlock. Khi ghi file, moi lenh trung gian duoc mo
 * thanh mot doan hop ngu co cung ngu nghia voi may ao kplrun.
 *
 * Trang thai may ao nam o thanh ghi saved (ecall khong ghi de chung):
 *   s0 = b   chi so tu cua day frame hien tai
 *   s1 = t   chi so tu cua dinh stack (ban dau -1)
 *   s2 = dia chi byte cua stack[0]
 * Dia chi ma KPL day len stack la chi so tu, khong phai dia chi byte.
 * O nho thu i nam tai s2 + i*4.
 *
 * Khung stack (giong may ao goc):
 *   b+0 gia tri tra ve, b+1 dynamic link, b+2 dia chi tra ve, b+3 static link
 *   b+4 tro di: tham so roi bien cuc bo
 */

#define VM_STACK_BYTES (8192 * 4)

static void emit_add_imm(FILE *f, const char *rd, const char *rs, int imm) {
  if (imm >= -2048 && imm <= 2047) {
    fprintf(f, "\taddi %s, %s, %d\n", rd, rs, imm);
  } else {
    fprintf(f, "\tli t6, %d\n", imm);
    fprintf(f, "\tadd %s, %s, t6\n", rd, rs);
  }
}

/* base(level): di theo static link (o b+3, lech 12 byte) dung `level` lan. */
static void emit_base(FILE *f, int level, const char *dest) {
  int i;
  fprintf(f, "\tmv %s, s0\n", dest);
  for (i = 0; i < level; i++) {
    fprintf(f, "\tslli t0, %s, 2\n", dest);
    fprintf(f, "\tadd t0, t0, s2\n");
    fprintf(f, "\tlw %s, 12(t0)\n", dest);
  }
}

static void emit_push(FILE *f, const char *reg) {
  fprintf(f, "\taddi s1, s1, 1\n");
  fprintf(f, "\tslli t0, s1, 2\n");
  fprintf(f, "\tadd t0, t0, s2\n");
  fprintf(f, "\tsw %s, 0(t0)\n", reg);
}

static void emit_load_top2(FILE *f) {
  /* t0 = &s[t], t2 = s[t], t1 = s[t-1] */
  fprintf(f, "\tslli t0, s1, 2\n");
  fprintf(f, "\tadd t0, t0, s2\n");
  fprintf(f, "\tlw t2, 0(t0)\n");
  fprintf(f, "\tlw t1, -4(t0)\n");
}

static void emit_store_reduced(FILE *f) {
  fprintf(f, "\tsw t1, -4(t0)\n");
  fprintf(f, "\taddi s1, s1, -1\n");
}

static void emit_comment(FILE *f, Instruction *ins) {
  fprintf(f, "\t# ");
  switch (ins->op) {
  case OP_LA: fprintf(f, "LA %d,%d  ; day base(p)+q", ins->p, ins->q); break;
  case OP_LV: fprintf(f, "LV %d,%d  ; day s[base(p)+q]", ins->p, ins->q); break;
  case OP_LC: fprintf(f, "LC %d", ins->q); break;
  case OP_LI: fprintf(f, "LI  ; s[t] = s[s[t]]"); break;
  case OP_INT: fprintf(f, "INT %d", ins->q); break;
  case OP_DCT: fprintf(f, "DCT %d", ins->q); break;
  case OP_J: fprintf(f, "J %d", ins->q); break;
  case OP_FJ: fprintf(f, "FJ %d  ; neu s[t]==0 thi nhay, roi pop", ins->q); break;
  case OP_HL: fprintf(f, "HL"); break;
  case OP_ST: fprintf(f, "ST  ; s[s[t-1]] = s[t]; t = t-2"); break;
  case OP_CALL: fprintf(f, "CALL %d,%d", ins->p, ins->q); break;
  case OP_EP: fprintf(f, "EP"); break;
  case OP_EF: fprintf(f, "EF"); break;
  case OP_RC: fprintf(f, "RC"); break;
  case OP_RI: fprintf(f, "RI"); break;
  case OP_WRC: fprintf(f, "WRC"); break;
  case OP_WRI: fprintf(f, "WRI"); break;
  case OP_WLN: fprintf(f, "WLN"); break;
  case OP_AD: fprintf(f, "AD"); break;
  case OP_SB: fprintf(f, "SB"); break;
  case OP_ML: fprintf(f, "ML"); break;
  case OP_DV: fprintf(f, "DV"); break;
  case OP_NEG: fprintf(f, "NEG"); break;
  case OP_CV: fprintf(f, "CV"); break;
  case OP_EQ: fprintf(f, "EQ"); break;
  case OP_NE: fprintf(f, "NE"); break;
  case OP_GT: fprintf(f, "GT"); break;
  case OP_LT: fprintf(f, "LT"); break;
  case OP_GE: fprintf(f, "GE"); break;
  case OP_LE: fprintf(f, "LE"); break;
  case OP_BP: fprintf(f, "BP"); break;
  default: fprintf(f, "op %d", ins->op); break;
  }
  fprintf(f, "\n");
}

static void emit_cmp(FILE *f, enum OpCode op) {
  emit_load_top2(f);
  switch (op) {
  case OP_EQ:
    fprintf(f, "\tsub t1, t1, t2\n");
    fprintf(f, "\tsltiu t1, t1, 1\n");
    break;
  case OP_NE:
    fprintf(f, "\tsub t1, t1, t2\n");
    fprintf(f, "\tsltu t1, zero, t1\n");
    break;
  case OP_LT:
    fprintf(f, "\tslt t1, t1, t2\n");
    break;
  case OP_GT:
    fprintf(f, "\tslt t1, t2, t1\n");
    break;
  case OP_GE:
    fprintf(f, "\tslt t1, t1, t2\n");
    fprintf(f, "\txori t1, t1, 1\n");
    break;
  case OP_LE:
    fprintf(f, "\tslt t1, t2, t1\n");
    fprintf(f, "\txori t1, t1, 1\n");
    break;
  default:
    break;
  }
  emit_store_reduced(f);
}

static void emit_arith(FILE *f, const char *op, int isDiv, int index) {
  emit_load_top2(f);
  if (isDiv) {
    fprintf(f, "\tbne t2, zero, DivOk%d\n", index);
    fprintf(f, "\tj rv_div0\n");
    fprintf(f, "DivOk%d:\n", index);
    fprintf(f, "\tdiv t1, t1, t2\n");
  } else {
    fprintf(f, "\t%s t1, t1, t2\n", op);
  }
  emit_store_reduced(f);
}

static void emit_instruction(FILE *f, Instruction *ins, int index) {
  switch (ins->op) {
  case OP_LA:
    emit_base(f, ins->p, "t1");
    emit_add_imm(f, "t1", "t1", ins->q);
    emit_push(f, "t1");
    break;
  case OP_LV:
    emit_base(f, ins->p, "t1");
    emit_add_imm(f, "t1", "t1", ins->q);
    fprintf(f, "\tslli t0, t1, 2\n");
    fprintf(f, "\tadd t0, t0, s2\n");
    fprintf(f, "\tlw t1, 0(t0)\n");
    emit_push(f, "t1");
    break;
  case OP_LC:
    fprintf(f, "\tli t1, %d\n", ins->q);
    emit_push(f, "t1");
    break;
  case OP_LI:
    fprintf(f, "\tslli t0, s1, 2\n");
    fprintf(f, "\tadd t0, t0, s2\n");
    fprintf(f, "\tlw t1, 0(t0)\n");
    fprintf(f, "\tslli t1, t1, 2\n");
    fprintf(f, "\tadd t1, t1, s2\n");
    fprintf(f, "\tlw t1, 0(t1)\n");
    fprintf(f, "\tsw t1, 0(t0)\n");
    break;
  case OP_INT:
    emit_add_imm(f, "s1", "s1", ins->q);
    break;
  case OP_DCT:
    emit_add_imm(f, "s1", "s1", -ins->q);
    break;
  case OP_J:
    fprintf(f, "\tj L%d\n", ins->q);
    break;
  case OP_FJ:
    fprintf(f, "\tslli t0, s1, 2\n");
    fprintf(f, "\tadd t0, t0, s2\n");
    fprintf(f, "\tlw t1, 0(t0)\n");
    fprintf(f, "\taddi s1, s1, -1\n");
    /* bne chi voi duoc +-4KB; nhay xa bang j. */
    fprintf(f, "\tbne t1, zero, FjSkip%d\n", index);
    fprintf(f, "\tj L%d\n", ins->q);
    fprintf(f, "FjSkip%d:\n", index);
    break;
  case OP_HL:
    fprintf(f, "\tj rv_halt\n");
    break;
  case OP_ST:
    fprintf(f, "\tslli t0, s1, 2\n");
    fprintf(f, "\tadd t0, t0, s2\n");
    fprintf(f, "\tlw t1, 0(t0)\n");
    fprintf(f, "\tlw t2, -4(t0)\n");
    fprintf(f, "\tslli t2, t2, 2\n");
    fprintf(f, "\tadd t2, t2, s2\n");
    fprintf(f, "\tsw t1, 0(t2)\n");
    fprintf(f, "\taddi s1, s1, -2\n");
    break;
  case OP_CALL:
    /*
     * Quy uoc goi cua kplc: INT 4, day doi so, DCT 4+n, roi CALL.
     * Luc nay t dang dung ngay truoc khung moi.
     *   s[t+2] = b, s[t+3] = dia chi lenh ke, s[t+4] = base(p)
     *   b = t+1, nhay toi than thu tuc.
     * Dia chi tra ve la nha L(index+1), tuc la lenh ngay sau CALL.
     */
    emit_base(f, ins->p, "t6");
    fprintf(f, "\taddi t1, s1, 2\n");
    fprintf(f, "\tslli t0, t1, 2\n");
    fprintf(f, "\tadd t0, t0, s2\n");
    fprintf(f, "\tsw s0, 0(t0)\n");
    fprintf(f, "\tla t1, L%d\n", index + 1);
    fprintf(f, "\tsw t1, 4(t0)\n");
    fprintf(f, "\tsw t6, 8(t0)\n");
    fprintf(f, "\taddi s0, s1, 1\n");
    fprintf(f, "\tj L%d\n", ins->q);
    break;
  case OP_EP:
    fprintf(f, "\tmv t5, s0\n");
    fprintf(f, "\taddi s1, t5, -1\n");
    fprintf(f, "\tslli t0, t5, 2\n");
    fprintf(f, "\tadd t0, t0, s2\n");
    fprintf(f, "\tlw t1, 8(t0)\n");
    fprintf(f, "\tlw s0, 4(t0)\n");
    fprintf(f, "\tjr t1\n");
    break;
  case OP_EF:
    fprintf(f, "\tmv t5, s0\n");
    fprintf(f, "\tmv s1, t5\n");
    fprintf(f, "\tslli t0, t5, 2\n");
    fprintf(f, "\tadd t0, t0, s2\n");
    fprintf(f, "\tlw t1, 8(t0)\n");
    fprintf(f, "\tlw s0, 4(t0)\n");
    fprintf(f, "\tjr t1\n");
    break;
  case OP_RC:
    fprintf(f, "\tjal ra, rv_read_char\n");
    emit_push(f, "a0");
    break;
  case OP_RI:
    fprintf(f, "\tjal ra, rv_read_int\n");
    emit_push(f, "a0");
    break;
  case OP_WRC:
    fprintf(f, "\tslli t0, s1, 2\n");
    fprintf(f, "\tadd t0, t0, s2\n");
    fprintf(f, "\tlw a0, 0(t0)\n");
    fprintf(f, "\tli a7, 11\n");
    fprintf(f, "\tecall\n");
    fprintf(f, "\taddi s1, s1, -1\n");
    break;
  case OP_WRI:
    fprintf(f, "\tslli t0, s1, 2\n");
    fprintf(f, "\tadd t0, t0, s2\n");
    fprintf(f, "\tlw a0, 0(t0)\n");
    fprintf(f, "\tli a7, 1\n");
    fprintf(f, "\tecall\n");
    fprintf(f, "\taddi s1, s1, -1\n");
    break;
  case OP_WLN:
    fprintf(f, "\tli a0, 10\n");
    fprintf(f, "\tli a7, 11\n");
    fprintf(f, "\tecall\n");
    break;
  case OP_AD: emit_arith(f, "add", 0, index); break;
  case OP_SB: emit_arith(f, "sub", 0, index); break;
  case OP_ML: emit_arith(f, "mul", 0, index); break;
  case OP_DV: emit_arith(f, "div", 1, index); break;
  case OP_NEG:
    fprintf(f, "\tslli t0, s1, 2\n");
    fprintf(f, "\tadd t0, t0, s2\n");
    fprintf(f, "\tlw t1, 0(t0)\n");
    fprintf(f, "\tsub t1, zero, t1\n");
    fprintf(f, "\tsw t1, 0(t0)\n");
    break;
  case OP_CV:
    fprintf(f, "\tslli t0, s1, 2\n");
    fprintf(f, "\tadd t0, t0, s2\n");
    fprintf(f, "\tlw t1, 0(t0)\n");
    fprintf(f, "\taddi s1, s1, 1\n");
    fprintf(f, "\tsw t1, 4(t0)\n");
    break;
  case OP_EQ:
  case OP_NE:
  case OP_GT:
  case OP_LT:
  case OP_GE:
  case OP_LE:
    emit_cmp(f, ins->op);
    break;
  case OP_BP:
    break;
  default:
    fprintf(f, "\tnop\n");
    break;
  }
}

static void emit_runtime(FILE *f) {
  fputs(
    "\n"
    "# ------------------------------------------------------------------\n"
    "# Ho tro chay: dung va nhap lieu.\n"
    "# ReadChar/ReadInt cua RARS doc ca dong. Bo dem duoi day tach lai\n"
    "# tung ky tu va tung so, giong scanf(\"%c\") va scanf(\"%d\") cua kplrun.\n"
    "# Cac ham nay chi dung t0-t6, a0-a7 va sp; khong dung s0, s1, s2.\n"
    "# ------------------------------------------------------------------\n"
    "rv_halt:\n"
    "\tli a0, 10\n"
    "\tli a7, 11\n"
    "\tecall\n"
    "\tla a0, press_msg\n"
    "\tli a7, 4\n"
    "\tecall\n"
    "\tli a7, 10\n"
    "\tecall\n"
    "\n"
    "rv_div0:\n"
    "\tli a0, 10\n"
    "\tli a7, 11\n"
    "\tecall\n"
    "\tla a0, press_msg\n"
    "\tli a7, 4\n"
    "\tecall\n"
    "\tla a0, div_msg\n"
    "\tli a7, 4\n"
    "\tecall\n"
    "\tli a7, 10\n"
    "\tecall\n"
    "\n"
    "rv_refill:\n"
    "\tla a0, in_buf\n"
    "\tli a1, 512\n"
    "\tli a7, 8\n"
    "\tecall\n"
    "\tla t0, in_buf\n"
    "\tli t1, 0\n"
    "rv_refill_len:\n"
    "\tlbu t2, 0(t0)\n"
    "\tbeq t2, zero, rv_refill_done\n"
    "\taddi t0, t0, 1\n"
    "\taddi t1, t1, 1\n"
    "\tj rv_refill_len\n"
    "rv_refill_done:\n"
    "\tla t6, in_pos\n"
    "\tsw zero, 0(t6)\n"
    "\tla t6, in_len\n"
    "\tsw t1, 0(t6)\n"
    "\tret\n"
    "\n"
    "rv_peek:\n"
    "\tla t6, in_pos\n"
    "\tlw t0, 0(t6)\n"
    "\tla t6, in_len\n"
    "\tlw t1, 0(t6)\n"
    "\tblt t0, t1, rv_peek_take\n"
    "\taddi sp, sp, -16\n"
    "\tsw ra, 12(sp)\n"
    "\tjal ra, rv_refill\n"
    "\tlw ra, 12(sp)\n"
    "\taddi sp, sp, 16\n"
    "\tla t6, in_pos\n"
    "\tlw t0, 0(t6)\n"
    "rv_peek_take:\n"
    "\tla t2, in_buf\n"
    "\tadd t2, t2, t0\n"
    "\tlbu a0, 0(t2)\n"
    "\tret\n"
    "\n"
    "rv_read_char:\n"
    "\tla t6, in_pos\n"
    "\tlw t0, 0(t6)\n"
    "\tla t6, in_len\n"
    "\tlw t1, 0(t6)\n"
    "\tblt t0, t1, rv_rc_take\n"
    "\taddi sp, sp, -16\n"
    "\tsw ra, 12(sp)\n"
    "\tjal ra, rv_refill\n"
    "\tlw ra, 12(sp)\n"
    "\taddi sp, sp, 16\n"
    "\tla t6, in_pos\n"
    "\tlw t0, 0(t6)\n"
    "\tla t6, in_len\n"
    "\tlw t1, 0(t6)\n"
    "\tbeq t1, zero, rv_rc_eof\n"
    "rv_rc_take:\n"
    "\tla t2, in_buf\n"
    "\tadd t2, t2, t0\n"
    "\tlbu a0, 0(t2)\n"
    "\taddi t0, t0, 1\n"
    "\tla t6, in_pos\n"
    "\tsw t0, 0(t6)\n"
    "\tret\n"
    "rv_rc_eof:\n"
    "\tli a0, 0\n"
    "\tret\n"
    "\n"
    "rv_read_int:\n"
    "\taddi sp, sp, -16\n"
    "\tsw ra, 12(sp)\n"
    "rv_ri_skip:\n"
    "\tjal ra, rv_peek\n"
    "\tli t0, 32\n"
    "\tbeq a0, t0, rv_ri_eat\n"
    "\tli t0, 9\n"
    "\tbeq a0, t0, rv_ri_eat\n"
    "\tli t0, 10\n"
    "\tbeq a0, t0, rv_ri_eat\n"
    "\tli t0, 13\n"
    "\tbeq a0, t0, rv_ri_eat\n"
    "\tli t0, 11\n"
    "\tbeq a0, t0, rv_ri_eat\n"
    "\tli t0, 12\n"
    "\tbeq a0, t0, rv_ri_eat\n"
    "\tj rv_ri_sign\n"
    "rv_ri_eat:\n"
    "\tjal ra, rv_read_char\n"
    "\tj rv_ri_skip\n"
    "rv_ri_sign:\n"
    "\tli t3, 1\n"
    "\tli t0, 45\n"
    "\tbne a0, t0, rv_ri_chkplus\n"
    "\tli t3, -1\n"
    "\tjal ra, rv_read_char\n"
    "\tjal ra, rv_peek\n"
    "\tj rv_ri_digits\n"
    "rv_ri_chkplus:\n"
    "\tli t0, 43\n"
    "\tbne a0, t0, rv_ri_digits\n"
    "\tjal ra, rv_read_char\n"
    "\tjal ra, rv_peek\n"
    "rv_ri_digits:\n"
    "\tli t4, 0\n"
    "rv_ri_loop:\n"
    "\tli t0, 48\n"
    "\tblt a0, t0, rv_ri_done\n"
    "\tli t0, 57\n"
    "\tbgt a0, t0, rv_ri_done\n"
    "\taddi t5, a0, -48\n"
    "\tli t0, 10\n"
    "\tmul t4, t4, t0\n"
    "\tadd t4, t4, t5\n"
    "\tjal ra, rv_read_char\n"
    "\tjal ra, rv_peek\n"
    "\tj rv_ri_loop\n"
    "rv_ri_done:\n"
    "\tmul a0, t4, t3\n"
    "\tlw ra, 12(sp)\n"
    "\taddi sp, sp, 16\n"
    "\tret\n",
    f);
}

static void writeRiscv(FILE *f) {
  int i;

  fprintf(f,
    "# Hop ngu RV32IM sinh tu chuong trinh KPL, chay bang RARS.\n"
    "# s0 = base frame (b), s1 = dinh stack (t), s2 = &stack[0]\n"
    "# Khung: [0] gia tri tra ve, [1] dynamic link, [2] dia chi tra ve,\n"
    "#        [3] static link, [4..] tham so va bien cuc bo.\n"
    ".data\n"
    ".align 2\n"
    "vm_stack: .space %d\n"
    "in_pos: .word 0\n"
    "in_len: .word 0\n"
    "in_buf: .space 512\n"
    "press_msg: .asciz \"Press any key to exit...\"\n"
    "div_msg: .asciz \"Runtime error: Divide by zero!\\n\"\n"
    ".text\n"
    ".globl main\n"
    "main:\n"
    "\tla s2, vm_stack\n"
    "\tli s0, 0\n"
    "\tli s1, -1\n",
    VM_STACK_BYTES);

  for (i = 0; i < codeBlock->codeSize; i++) {
    fprintf(f, "L%d:", i);
    emit_comment(f, &codeBlock->code[i]);
    emit_instruction(f, &codeBlock->code[i], i);
  }
  fprintf(f, "L%d:\n\tj rv_halt\n", codeBlock->codeSize);
  emit_runtime(f);
}

void printCodeBuffer(void) {
  writeRiscv(stdout);
}

void cleanCodeBuffer(void) {
  freeCodeBlock(codeBlock);
}

int serialize(char* fileName) {
  FILE* f;

  f = fopen(fileName, "w");
  if (f == NULL) return IO_ERROR;
  writeRiscv(f);
  fclose(f);
  return IO_SUCCESS;
}
