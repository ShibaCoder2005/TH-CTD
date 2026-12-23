/* 
 * @copyright (c) 2008, Hedspi, Hanoi University of Technology
 * @author Huu-Duc Nguyen
 * @version 1.0
 *
 * Sinh hợp ngữ RISC-V (RV32IM) chạy trên RARS.
 *
 * Mã sinh ra vẫn tính toán trên một ngăn xếp như máy ảo gốc, mỗi ô 4 byte,
 * ngăn xếp mọc lên phía địa chỉ cao. Các thanh ghi được giữ cố định:
 *   s0  đáy khung hiện tại (b)
 *   s1  đỉnh ngăn xếp (t), trỏ vào ô trên cùng
 *   s2  giới hạn trên của ngăn xếp
 *   s3  ký tự đã đọc trước nhưng chưa dùng, -1 nếu không có
 *
 * Khung: 0(s0) giá trị trả về, 4(s0) liên kết động, 8(s0) địa chỉ trả về,
 *        12(s0) liên kết tĩnh, từ 16(s0) là tham số rồi biến cục bộ.
 *
 * Parser tính chỉ số mảng theo ô chứ không theo byte, nên địa chỉ nằm trên
 * ngăn xếp cũng tính theo ô (địa chỉ byte chia 4). Khi truy cập mới nhân lại.
 */

#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include "reader.h"
#include "codegen.h"  

#define STACK_SIZE 2048   // số ô, bằng mặc định của kplrun

extern SymTab* symtab;

extern Object* readiFunction;
extern Object* readcFunction;
extern Object* writeiProcedure;
extern Object* writecProcedure;
extern Object* writelnProcedure;

static FILE* code;          // mã sinh ra nằm tạm ở đây, dịch xong mới ghi ra file
static int labelCount = 0;  // nhãn đánh số từ 1, số 0 (DC_VALUE) nghĩa là chưa biết đích

/******************* Các hàm phụ ******************************/

// In một lệnh, cú pháp như printf
static void emit(const char* format, ...) {
  va_list args;
  va_start(args, format);
  fputc('\t', code);
  vfprintf(code, format, args);
  fputc('\n', code);
  va_end(args);
}

static void emitLabel(int label) {
  fprintf(code, "L%d:\n", label);
}

static void push(const char* reg) {
  emit("addi s1, s1, 4");
  emit("sw %s, 0(s1)", reg);
}

static void pop(const char* reg) {
  emit("lw %s, 0(s1)", reg);
  emit("addi s1, s1, -4");
}

// Đưa hai toán hạng vào t0, t1. Kết quả sẽ ghi đè lên ô của t0.
static void loadOperands(void) {
  pop("t1");
  emit("lw t0, 0(s1)");
}

static void storeTop(void) {
  emit("sw t0, 0(s1)");
}

static void binary(const char* op) {
  loadOperands();
  emit("%s t0, t0, t1", op);
  storeTop();
}

// t0 = đáy khung của phạm vi nằm ngoài `level` mức, lần theo liên kết tĩnh
static void loadBase(int level) {
  emit("mv t0, s0");
  while (level-- > 0)
    emit("lw t0, 12(t0)");
}

// t0 = địa chỉ byte của biến. Dùng li vì offset có thể vượt 12 bit của addi.
static void loadAddress(int level, int offset) {
  loadBase(level);
  emit("li t1, %d", 4 * offset);
  emit("add t0, t0, t1");
}

/******************* Biến, tham số, lời gọi ******************************/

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

/******************* Từng lệnh ******************************/

void genLA(int level, int offset) {
  loadAddress(level, offset);
  emit("srli t0, t0, 2");
  push("t0");
}

void genLV(int level, int offset) {
  loadAddress(level, offset);
  emit("lw t0, 0(t0)");
  push("t0");
}

void genLC(WORD constant) {
  emit("li t0, %d", constant);
  push("t0");
}

// Thay địa chỉ trên đỉnh bằng giá trị tại địa chỉ đó
void genLI(void) {
  emit("lw t0, 0(s1)");
  emit("slli t0, t0, 2");
  emit("lw t0, 0(t0)");
  storeTop();
}

// Cấp phát thêm ô. Chỉ kiểm tra tràn ở đây vì lời gọi nào cũng đi qua INT.
void genINT(int delta) {
  int ok = ++labelCount;
  emit("li t0, %d", 4 * delta);
  emit("add s1, s1, t0");
  emit("bltu s1, s2, L%d", ok);
  emit("j stack_overflow");
  emitLabel(ok);
}

void genDCT(int delta) {
  emit("li t0, %d", 4 * delta);
  emit("sub s1, s1, t0");
}

// Nhảy tới. Nếu chưa biết đích thì đặt trước một nhãn, updateJ sẽ in nhãn đó.
Instruction* genJ(CodeAddress label) {
  Instruction* jump = NULL;
  if (label == DC_VALUE) {
    jump = (Instruction*) malloc(sizeof(Instruction));
    jump->q = label = ++labelCount;
  }
  emit("j L%d", label);
  return jump;
}

// Nhảy khi điều kiện sai. Lệnh rẽ nhánh chỉ với tới 4KB nên phải nhờ j đi xa.
Instruction* genFJ(CodeAddress label) {
  Instruction* jump;
  int skip = ++labelCount;
  pop("t0");
  emit("bnez t0, L%d", skip);
  jump = genJ(label);
  emitLabel(skip);
  return jump;
}

void genHL(void) {
  emit("j halt");
}

void genST(void) {
  pop("t1");
  pop("t0");
  emit("slli t0, t0, 2");
  emit("sw t1, 0(t0)");
}

// Đối số đã nằm sẵn trong khung mới, ngay trên đỉnh ngăn xếp.
// Chỉ còn điền ba ô liên kết rồi chuyển s0 sang khung đó.
void genCALL(int level, CodeAddress label) {
  int back = ++labelCount;
  loadBase(level);
  emit("la ra, L%d", back);
  emit("sw s0, 8(s1)");
  emit("sw ra, 12(s1)");
  emit("sw t0, 16(s1)");
  emit("addi s0, s1, 4");
  emit("j L%d", label);
  emitLabel(back);
}

// Trả lại khung và quay về nơi gọi
static void genReturn(void) {
  emit("lw ra, 8(s0)");
  emit("lw s0, 4(s0)");
  emit("ret");
}

void genEP(void) {
  emit("addi s1, s0, -4");
  genReturn();
}

// Khác thủ tục ở chỗ ô giá trị trả về được giữ lại trên đỉnh
void genEF(void) {
  emit("mv s1, s0");
  genReturn();
}

void genRC(void) {
  emit("jal read_char");
  push("a0");
}

void genRI(void) {
  emit("jal read_int");
  push("a0");
}

void genWRC(void) {
  pop("a0");
  emit("li a7, 11");
  emit("ecall");
}

void genWRI(void) {
  pop("a0");
  emit("li a7, 1");
  emit("ecall");
}

void genWLN(void) {
  emit("li a0, 10");
  emit("li a7, 11");
  emit("ecall");
}

void genAD(void) {
  binary("add");
}

void genSB(void) {
  binary("sub");
}

void genML(void) {
  binary("mul");
}

// RISC-V không báo lỗi khi chia cho 0 nên phải tự kiểm tra
void genDV(void) {
  int ok = ++labelCount;
  loadOperands();
  emit("bnez t1, L%d", ok);
  emit("j divide_by_zero");
  emitLabel(ok);
  emit("div t0, t0, t1");
  storeTop();
}

void genNEG(void) {
  emit("lw t0, 0(s1)");
  emit("neg t0, t0");
  storeTop();
}

void genCV(void) {
  emit("lw t0, 0(s1)");
  push("t0");
}

void genEQ(void) {
  loadOperands();
  emit("sub t0, t0, t1");
  emit("seqz t0, t0");
  storeTop();
}

void genNE(void) {
  loadOperands();
  emit("sub t0, t0, t1");
  emit("snez t0, t0");
  storeTop();
}

void genGT(void) {
  binary("sgt");
}

void genLT(void) {
  binary("slt");
}

// a >= b là phủ định của a < b
void genGE(void) {
  loadOperands();
  emit("slt t0, t0, t1");
  emit("xori t0, t0, 1");
  storeTop();
}

void genLE(void) {
  loadOperands();
  emit("sgt t0, t0, t1");
  emit("xori t0, t0, 1");
  storeTop();
}

// Parser luôn gọi updateJ đúng tại đích nhảy, nên chỉ cần in nhãn ra đây
void updateJ(Instruction* jmp, CodeAddress label) {
  emitLabel(jmp->q);
  free(jmp);
}

void updateFJ(Instruction* jmp, CodeAddress label) {
  updateJ(jmp, label);
}

// "Địa chỉ" của đoạn mã sắp sinh là một nhãn mới
CodeAddress getCurrentCodeAddress(void) {
  emitLabel(++labelCount);
  return labelCount;
}

int isPredefinedFunction(Object* func) {
  return ((func == readiFunction) || (func == readcFunction));
}

int isPredefinedProcedure(Object* proc) {
  return ((proc == writeiProcedure) || (proc == writecProcedure) || (proc == writelnProcedure));
}

/******************* Phần đầu và phần cuối file .s ******************************/

// Chừa thêm 1024 ô phía trên giới hạn cho các giá trị tạm của biểu thức
static const char* prologue =
  "\t.data\n"
  "stack:\t.space %d\n"
  "char:\t.space 1\n"
  "exit_msg:\t.asciz \"\\nPress any key to exit...\"\n"
  "div_msg:\t.asciz \"Runtime error: Divide by zero!\\n\"\n"
  "stack_msg:\t.asciz \"Runtime error: Stack overflow!\\n\"\n"
  "\t.text\n"
  "\tla s0, stack\n"
  "\taddi s1, s0, -4\n"
  "\tli s2, %d\n"
  "\tadd s2, s0, s2\n"
  "\tli s3, -1\n";

// Các đoạn dùng chung: kết thúc, báo lỗi và nhập dữ liệu
static const char* runtime =
  "\n"
  "halt:\n"
  "\tla a0, exit_msg\n"
  "\tli a7, 4\n"
  "\tecall\n"
  "\tli a7, 10\n"
  "\tecall\n"
  "\n"
  "divide_by_zero:\n"
  "\tla s4, div_msg\n"
  "\tj fail\n"
  "stack_overflow:\n"
  "\tla s4, stack_msg\n"
  "fail:\n"
  "\tla a0, exit_msg\n"
  "\tli a7, 4\n"
  "\tecall\n"
  "\tmv a0, s4\n"
  "\tecall\n"
  "\tli a7, 10\n"
  "\tecall\n"
  "\n"
  "# a0 = ký tự kế tiếp, -1 nếu hết dữ liệu\n"
  "read_char:\n"
  "\tmv t0, s3\n"
  "\tli s3, -1\n"
  "\tbgez t0, read_char_end\n"
  "\tli a0, 0\n"
  "\tla a1, char\n"
  "\tli a2, 1\n"
  "\tli a7, 63\n"
  "\tecall\n"
  "\tli t0, -1\n"
  "\tblez a0, read_char_end\n"
  "\tlbu t0, 0(a1)\n"
  "read_char_end:\n"
  "\tmv a0, t0\n"
  "\tret\n"
  "\n"
  "# a0 = số nguyên kế tiếp. Ký tự đứng ngay sau số được cất vào s3\n"
  "# để READC đọc tiếp được, giống scanf(\"%d\").\n"
  "read_int:\n"
  "\tmv t6, ra\n"
  "skip_space:\n"
  "\tjal read_char\n"
  "\tli t0, ' '\n"
  "\tbeq a0, t0, skip_space\n"
  "\taddi t1, a0, -9\n"
  "\tli t0, 5\n"
  "\tbltu t1, t0, skip_space\t# \\t \\n \\v \\f \\r\n"
  "\tli t2, 0\n"
  "\tli t3, 1\n"
  "\tli t0, '+'\n"
  "\tbeq a0, t0, skip_sign\n"
  "\tli t0, '-'\n"
  "\tbne a0, t0, read_digit\n"
  "\tli t3, -1\n"
  "skip_sign:\n"
  "\tjal read_char\n"
  "read_digit:\n"
  "\taddi t1, a0, -48\n"
  "\tli t0, 10\n"
  "\tbgeu t1, t0, read_int_end\n"
  "\tmul t2, t2, t0\n"
  "\tadd t2, t2, t1\n"
  "\tjal read_char\n"
  "\tj read_digit\n"
  "read_int_end:\n"
  "\tmv s3, a0\n"
  "\tmul a0, t2, t3\n"
  "\tjr t6\n";

void initCodeBuffer(void) {
  code = tmpfile();
  if (code == NULL) {
    perror("kplc");
    exit(1);
  }
}

void cleanCodeBuffer(void) {
  fclose(code);
}

static void writeProgram(FILE* f) {
  int c;
  fprintf(f, prologue, 4 * (STACK_SIZE + 1024), 4 * STACK_SIZE);
  rewind(code);
  while ((c = fgetc(code)) != EOF)
    fputc(c, f);
  fputs(runtime, f);
}

void printCodeBuffer(void) {
  writeProgram(stdout);
}

int serialize(char* fileName) {
  FILE* f = fopen(fileName, "w");
  if (f == NULL) return IO_ERROR;
  writeProgram(f);
  fclose(f);
  return IO_SUCCESS;
}
