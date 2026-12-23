---
title: "Bảng ký hiệu cho phân tích ngữ nghĩa KPL"
subtitle: "Bài 4 — Semantic Analysis (1)"
author: "Nguyễn Anh Phong — 20230096"
date: "29/10/2026"
lang: vi
titlepage: true
titlepage-color: "1C3D5A"
titlepage-text-color: "FFFFFF"
titlepage-rule-color: "FFFFFF"
toc: true
toc-own-page: true
numbersections: true
listings: true
listings-disable-line-numbers: true
colorlinks: true
linkcolor: NavyBlue
book: false
code-block-font-size: \scriptsize
header-includes:
  - |
    \usepackage{tikz}
    \usetikzlibrary{arrows.meta,positioning,fit,shapes.geometric,calc}
    \lstset{
      basicstyle=\ttfamily\scriptsize,
      breaklines=true,
      columns=fullflexible,
      keepspaces=true,
      showstringspaces=false,
      frame=single,
      framerule=0.3pt,
      xleftmargin=0.4em,
      framexleftmargin=0.4em
    }
    \tikzset{
      box/.style={draw, rounded corners=2pt, align=center, inner sep=4pt, font=\small},
      every picture/.style={baseline=(current bounding box.north)}
    }
---

# Nguồn của tài liệu

**Tài liệu này do AI viết.** Nội dung được viết lại từ bộ slide và từ mã nguồn bài tập, không phải bài giảng gốc.

| Mục | Thông tin |
|---|---|
| Bộ slide | *Experiment in Compiler Construction — Semantic Analysis* |
| Tên tiếng Việt trên bìa | Phân tích ngữ nghĩa (1) |
| Tệp slide | `Bai 4/l4-semantics-analysis-1.pdf` |
| Tác giả slide | Nguyễn Hữu Đức (Huu-Duc Nguyen) |
| Cơ quan trên slide | Khoa Hệ thống thông tin, Khoa Công nghệ thông tin, Đại học Bách khoa Hà Nội |
| Mã nguồn gốc | `symtab.h`, `symtab.c`, `debug.c`, `main.c`, bản quyền 2008, Hedspi, Hanoi University of Technology, tác giả Huu-Duc Nguyen |
| Phần bài làm được giải thích | Các hàm còn trống trong `Bai 4/day1/incompleted/symtab.c` |

Phông chữ của tài liệu là **Computer Modern**, dùng bộ Latin Modern của TeX. Đây là dạng Computer Modern đi kèm XeLaTeX.

# Bảng ký hiệu nằm ở đâu

Sau khi phân tích từ vựng và phân tích cú pháp, chương trình dịch còn phải biết mỗi tên nghĩa là gì: hằng, biến, kiểu, hàm hay thủ tục, thuộc phạm vi nào, và kiểu của nó có khớp với chỗ dùng hay không. Bảng ký hiệu là nơi lưu những thông tin đó.

```{=latex}
\noindent
\begin{minipage}[t]{0.48\linewidth}
\vspace{0pt}
\begin{lstlisting}[language=C]
typedef struct SymTab_ {
  Object* program;
  Scope* currentScope;
  ObjectNode *globalObjectList;
} SymTab;
\end{lstlisting}
\end{minipage}\hfill
\begin{minipage}[t]{0.48\linewidth}
\vspace{0pt}
\centering
\begin{tikzpicture}[
  node distance=4mm,
  arr/.style={-{Stealth[length=2mm]}, thick}
]
  \node[box, fill=blue!8] (src) {mã nguồn KPL};
  \node[box, fill=blue!8, below=of src] (scan) {từ vựng};
  \node[box, fill=blue!8, below=of scan] (parse) {cú pháp};
  \node[box, fill=orange!20, below=of parse] (st) {bảng ký hiệu};
  \node[box, fill=green!12, below=of st] (sem) {ngữ nghĩa};
  \draw[arr] (src) -- (scan);
  \draw[arr] (scan) -- (parse);
  \draw[arr] (parse) -- (st);
  \draw[arr] (st) -- (sem);
\end{tikzpicture}

{\footnotesize Hình: bảng ký hiệu đứng giữa cú pháp và kiểm tra ngữ nghĩa.}
\end{minipage}
```

`SymTab` có ba phần. `program` trỏ tới đối tượng chương trình. `currentScope` là phạm vi đang được khai báo. `globalObjectList` chứa các hàm và thủ tục có sẵn: `READC`, `READI`, `WRITEI`, `WRITEC`, `WRITELN`.

# Phạm vi lồng nhau

Một khối `Begin`/`End`, một hàm hoặc một thủ tục là một phạm vi. Phạm vi bên trong nhìn thấy tên của phạm vi bên ngoài, nhưng tên bên trong che tên bên ngoài cùng chữ.

```{=latex}
\noindent
\begin{minipage}[t]{0.50\linewidth}
\vspace{0pt}
\begin{lstlisting}[language=C]
struct Scope_ {
  ObjectNode *objList;
  Object *owner;
  struct Scope_ *outer;
};

void enterBlock(Scope* scope) {
  symtab->currentScope = scope;
}

void exitBlock(void) {
  symtab->currentScope =
    symtab->currentScope->outer;
}
\end{lstlisting}
\end{minipage}\hfill
\begin{minipage}[t]{0.46\linewidth}
\vspace{0pt}
\centering
\begin{tikzpicture}[
  node distance=3mm,
  arr/.style={-{Stealth[length=2mm]}}
]
  \node[box, fill=orange!25] (cur) {\texttt{currentScope}};
  \node[box, fill=yellow!25, below=of cur] (p) {scope của \texttt{p}\\ \texttt{v1}, \texttt{c1}, \texttt{v2}};
  \node[box, fill=blue!10, below=of p] (prg) {scope của \texttt{PRG}\\ \texttt{c1}, \texttt{f}, \texttt{p}};
  \draw[arr] (cur) -- (p);
  \draw[arr] (p) -- node[right, font=\scriptsize] {\texttt{outer}} (prg);
  \draw[arr] (prg) -- node[right, font=\scriptsize] {\texttt{outer = NULL}} ++(0,-0.7);
\end{tikzpicture}

{\footnotesize Hình: vào thủ tục \texttt{p} thì phạm vi hiện tại là \texttt{p}, phạm vi ngoài là chương trình.}
\end{minipage}
```

`owner` cho biết phạm vi thuộc đối tượng nào. `objList` là danh sách tên khai báo ngay trong phạm vi đó. `outer` nối ra phạm vi bao ngoài.

Ví dụ, chương trình `PRG` có hằng `c1 = 10`. Thủ tục `p` khai báo lại `c1 = 'a'`. Khi đang ở trong `p`, tìm `c1` phải gặp hằng ký tự. Khi đã `exitBlock`, `currentScope` trở lại `PRG` và `c1` lại là số 10.

# Kiểu dữ liệu

KPL ở bài này có ba lớp kiểu: `TP_INT`, `TP_CHAR` và `TP_ARRAY`. Mảng nhớ kích thước và kiểu phần tử. Phần tử có thể lại là mảng, nên kiểu là một cây.

```{=latex}
\noindent
\begin{minipage}[t]{0.52\linewidth}
\vspace{0pt}
\begin{lstlisting}[language=C]
Type* makeArrayType(int arraySize,
                    Type* elementType) {
  Type* type = (Type*) malloc(sizeof(Type));
  type->typeClass = TP_ARRAY;
  type->arraySize = arraySize;
  type->elementType = elementType;
  return type;
}

/* v2 : Array(10) of Array(10) of Integer */
obj->varAttrs->type =
  makeArrayType(10,
    makeArrayType(10, makeIntType()));
\end{lstlisting}
\end{minipage}\hfill
\begin{minipage}[t]{0.44\linewidth}
\vspace{0pt}
\centering
\begin{tikzpicture}[
  level distance=8mm,
  level 1/.style={sibling distance=18mm},
  every node/.style={box, font=\scriptsize}
]
  \node[fill=orange!20] {Arr\\10}
    child { node[fill=orange!15] {Arr\\10}
      child { node[fill=green!15] {Int} }
    };
\end{tikzpicture}

{\footnotesize Hình: kiểu của biến \texttt{v2} trong \texttt{main.c}.}
\end{minipage}
```

`duplicateType` dựng một cây mới, cùng hình dạng với cây cũ. Với `Int` và `Char` chỉ cần chép `typeClass`. Với mảng thì chép kích thước rồi gọi lại cho kiểu phần tử. Hai biến vì thế không dùng chung một nút kiểu. Giải phóng một biến không làm hỏng biến kia.

`compareType` trả về 1 khi hai cây cùng lớp. Với mảng, kích thước phải bằng nhau và kiểu phần tử phải so sánh được. `Arr(10, Int)` khác `Arr(10, Char)` và cũng khác `Arr(5, Int)`.

`freeType` đi xuống phần tử trước, rồi giải phóng chính nút đó. Gọi `free` cho nút mảng trước khi giải phóng phần tử sẽ mất con trỏ `elementType`.

# Đối tượng và thuộc tính

Mọi tên trong bảng là một `Object`: có chuỗi tên, một loại `ObjectKind`, và đúng một nhóm thuộc tính. Các nhóm kia không được cấp phát.

```{=latex}
\noindent
\begin{minipage}[t]{0.54\linewidth}
\vspace{0pt}
\begin{lstlisting}[language=C]
Object* createVariableObject(char *name) {
  Object* obj = (Object*) malloc(sizeof(Object));
  strcpy(obj->name, name);
  obj->kind = OBJ_VARIABLE;
  obj->varAttrs = (VariableAttributes*)
      malloc(sizeof(VariableAttributes));
  obj->varAttrs->type = NULL;
  obj->varAttrs->scope = symtab->currentScope;
  return obj;
}
\end{lstlisting}
\end{minipage}\hfill
\begin{minipage}[t]{0.42\linewidth}
\vspace{0pt}
\centering
\begin{tikzpicture}[node distance=2.5mm]
  \node[box, fill=blue!8, font=\scriptsize] (o) {Object \texttt{v1}\\ kind = biến};
  \node[box, fill=green!12, font=\scriptsize, below=of o] (a) {varAttrs\\ type $\to$ Int\\ scope $\to$ PRG};
  \draw[-{Stealth[length=2mm]}] (o) -- (a);
\end{tikzpicture}

{\footnotesize Hình: một biến chỉ giữ nhánh \texttt{varAttrs}.}
\end{minipage}
```

Bảy loại và thuộc tính tương ứng:

| Loại | Hàm tạo | Thuộc tính chính |
|---|---|---|
| Chương trình | `createProgramObject` | một scope, `outer` là `NULL` |
| Hằng | `createConstantObject` | `ConstantValue`: số hoặc ký tự |
| Kiểu | `createTypeObject` | `actualType` trỏ tới cây kiểu |
| Biến | `createVariableObject` | kiểu, và scope tại lúc tạo |
| Hàm | `createFunctionObject` | danh sách tham số, kiểu trả về, scope riêng |
| Thủ tục | `createProcedureObject` | danh sách tham số, scope riêng |
| Tham số | `createParameterObject` | `PARAM_VALUE` hoặc `PARAM_REFERENCE`, kiểu, hàm hoặc thủ tục sở hữu |

Hằng số và hằng ký tự được tách riêng vì giá trị nằm trong một union:

```{=latex}
\noindent
\begin{minipage}[t]{0.50\linewidth}
\vspace{0pt}
\begin{lstlisting}[language=C]
ConstantValue* makeIntConstant(int i) {
  ConstantValue* value =
    (ConstantValue*) malloc(sizeof(ConstantValue));
  value->type = TP_INT;
  value->intValue = i;
  return value;
}

ConstantValue* makeCharConstant(char ch) {
  ConstantValue* value =
    (ConstantValue*) malloc(sizeof(ConstantValue));
  value->type = TP_CHAR;
  value->charValue = ch;
  return value;
}
\end{lstlisting}
\end{minipage}\hfill
\begin{minipage}[t]{0.46\linewidth}
\vspace{0pt}
\centering
\begin{tikzpicture}[node distance=6mm]
  \node[box, fill=yellow!30, font=\scriptsize] (a) {\texttt{c1}\\ TP\_INT\\ intValue = 10};
  \node[box, fill=yellow!30, font=\scriptsize, right=of a] (b) {\texttt{c2}\\ TP\_CHAR\\ charValue = 'a'};
\end{tikzpicture}

{\footnotesize Hình: hai hằng trong chương trình \texttt{PRG}. Cùng cấu trúc, khác nhánh union.}
\end{minipage}
```

`duplicateConstantValue` cấp phát một bản mới. Sửa bản sao không đổi hằng gốc.

Hàm và thủ tục tạo sẵn một scope rỗng. Scope đó có `owner` là chính hàm hoặc thủ tục, và `outer` là `currentScope` tại thời điểm tạo. Vì vậy hàm khai báo trong chương trình có phạm vi ngoài là chương trình.

Tham số truyền trị và tham số truyền biến chỉ khác `ParamKind`. Trên slide và trong `debug.c`, tham số `Var` được in thành `Param VAR`.

# Đưa tên vào phạm vi

`declareObject` luôn nối đối tượng vào `objList` của phạm vi hiện tại. Nếu đó là tham số, hàm còn nối thêm vào `paramList` của hàm hoặc thủ tục đang sở hữu scope. Cùng một đối tượng nằm ở hai danh sách.

```{=latex}
\noindent
\begin{minipage}[t]{0.52\linewidth}
\vspace{0pt}
\begin{lstlisting}[language=C]
void declareObject(Object* obj) {
  if (obj->kind == OBJ_PARAMETER) {
    Object* owner = symtab->currentScope->owner;
    if (owner->kind == OBJ_FUNCTION)
      addObject(&(owner->funcAttrs->paramList), obj);
    else if (owner->kind == OBJ_PROCEDURE)
      addObject(&(owner->procAttrs->paramList), obj);
  }
  addObject(&(symtab->currentScope->objList), obj);
}
\end{lstlisting}
\end{minipage}\hfill
\begin{minipage}[t]{0.44\linewidth}
\vspace{0pt}
\centering
\begin{tikzpicture}[
  node distance=3mm,
  every node/.style={font=\scriptsize, box}
]
  \node[fill=orange!20] (f) {hàm \texttt{f}};
  \node[fill=blue!8, below left=6mm and -2mm of f] (pl) {paramList};
  \node[fill=blue!8, below right=6mm and -2mm of f] (ol) {objList của scope};
  \node[fill=green!15, below=9mm of f] (p1) {tham số \texttt{p1}};
  \draw[-{Stealth}] (f) -- (pl);
  \draw[-{Stealth}] (f) -- (ol);
  \draw[-{Stealth}] (pl) -- (p1);
  \draw[-{Stealth}] (ol) -- (p1);
\end{tikzpicture}

{\footnotesize Hình: \texttt{p1} chỉ là một đối tượng, nhưng có hai đường dẫn tới.}
\end{minipage}
```

Hai đường dẫn này quyết định cách giải phóng bộ nhớ. `freeReferenceList` chỉ giải phóng các nút `ObjectNode` của `paramList`, không giải phóng `Object`. `freeScope` đi qua `objList` và mới gọi `freeObject`. Nếu cả hai danh sách cùng giải phóng đối tượng, `p1` bị giải phóng hai lần.

`findObject` đi tuần tự trên một danh sách và so sánh `name`. Hàm trả về đối tượng đầu tiên trùng tên, hoặc `NULL` nếu hết danh sách. Bài này chưa tự đi theo `outer`. Muốn tìm theo quy tắc che tên, người gọi phải tìm ở scope hiện tại trước, rồi mới tìm scope ngoài.

Ví dụ tìm trong scope của thủ tục `p`:

1. `findObject(scope_p, "c1")` gặp hằng ký tự `'a'`.
2. `findObject(scope_p, "v1")` gặp tham số trị kiểu `Int`.
3. `findObject(scope_p, "f")` trả về `NULL`, vì `f` nằm ở scope của `PRG`.

# Ví dụ chương trình `PRG`

`main.c` không đọc file KPL. Nó dựng bằng tay một bảng ký hiệu đúng với chương trình sau, rồi in bằng `printObject`.

```{=latex}
\noindent
\begin{minipage}[t]{0.48\linewidth}
\vspace{0pt}
\begin{lstlisting}
Program PRG;
Const c1 = 10;
      c2 = 'a';
Type  t1 = Array(.10.) Of Integer;
Var   v1 : Integer;
      v2 : Array(.10.) Of
             Array(.10.) Of Integer;

Function f(p1: Integer;
           Var p2: Char): Integer;
Begin End;

Procedure p(v1: Integer);
Const c1 = 'a';
      c3 = 10;
Type  t1 = Integer;
      t2 = Array(.10.) Of Integer;
Var   v2 : Array(.10.) Of Integer;
      v3 : Char;
Begin End;

Begin End.
\end{lstlisting}
\end{minipage}\hfill
\begin{minipage}[t]{0.50\linewidth}
\vspace{0pt}
\centering
\begin{tikzpicture}[node distance=1.5mm, every node/.style={box, font=\scriptsize, anchor=north}]
  \node[fill=blue!12] (prg) {PRG};
  \node[fill=yellow!25, below=of prg] (c1) {c1 = 10};
  \node[fill=yellow!25, below=of c1] (c2) {c2 = 'a'};
  \node[fill=green!12, below=of c2] (t1) {t1 = Arr(10, Int)};
  \node[below=of t1] (v1) {v1 : Int};
  \node[fill=orange!20, below=of v1] (f) {hàm f : Int};
  \node[below=of f] (p1) {p1 : Int \quad VAR p2 : Char};
  \node[fill=orange!15, below=of p1] (p) {thủ tục p};
  \node[fill=yellow!25, below=of p] (pc1) {c1 = 'a' \quad v3 : Char};
  \draw[-{Stealth[length=1.6mm]}] (prg) -- (c1);
  \draw[-{Stealth[length=1.6mm]}] (c1) -- (c2);
  \draw[-{Stealth[length=1.6mm]}] (c2) -- (t1);
  \draw[-{Stealth[length=1.6mm]}] (t1) -- (v1);
  \draw[-{Stealth[length=1.6mm]}] (v1) -- (f);
  \draw[-{Stealth[length=1.6mm]}] (f) -- (p1);
  \draw[-{Stealth[length=1.6mm]}] (p1) -- (p);
  \draw[-{Stealth[length=1.6mm]}] (p) -- (pc1);
\end{tikzpicture}

{\footnotesize Hình: cây tên mà \texttt{main.c} tạo. Trong \texttt{p}, \texttt{c1} là ký tự, khác \texttt{c1} của \texttt{PRG}.}
\end{minipage}
```

Đoạn C tương ứng với hàm `f` cho thấy thứ tự bắt buộc: tạo đối tượng, khai báo nó ở scope ngoài, rồi mới `enterBlock` vào scope của chính nó.

```{=latex}
\noindent
\begin{minipage}[t]{0.56\linewidth}
\vspace{0pt}
\begin{lstlisting}[language=C]
obj = createFunctionObject("f");
obj->funcAttrs->returnType = makeIntType();
declareObject(obj);

enterBlock(obj->funcAttrs->scope);
obj = createParameterObject(
    "p1", PARAM_VALUE,
    symtab->currentScope->owner);
obj->paramAttrs->type = makeIntType();
declareObject(obj);

obj = createParameterObject(
    "p2", PARAM_REFERENCE,
    symtab->currentScope->owner);
obj->paramAttrs->type = makeCharType();
declareObject(obj);
exitBlock();
\end{lstlisting}
\end{minipage}\hfill
\begin{minipage}[t]{0.40\linewidth}
\vspace{0pt}
\centering
\begin{tikzpicture}[node distance=3.2mm]
  \node[box, fill=blue!10, font=\scriptsize] (g) {scope PRG};
  \node[box, fill=orange!20, font=\scriptsize, below=of g] (f) {scope f\\ owner = f};
  \node[box, font=\scriptsize, below=of f] (ps) {p1 trị, p2 biến};
  \draw[-{Stealth}] (g) -- node[right, font=\scriptsize] {enter} (f);
  \draw[-{Stealth}] (f) -- (ps);
  \draw[-{Stealth}, dashed] (f.east) .. controls +(8mm,4mm) and +(8mm,-4mm) .. node[right, font=\scriptsize] {exit} (g.east);
\end{tikzpicture}

{\footnotesize Hình: vào scope của \texttt{f} để khai báo tham số, rồi thoát về \texttt{PRG}.}
\end{minipage}
```

Nếu tạo tham số trước khi `enterBlock`, `declareObject` sẽ gắn tham số vào scope của chương trình, không phải scope của hàm. `owner` lúc đó cũng không phải `f`.

Chạy `./symtab` in đúng cây này. Dòng `Function f : Int` được theo bởi `Param p1 : Int` và `Param VAR p2 : Char`. Trong thủ tục `p`, hằng `c1` in ra `'a'`.

# Giải phóng bộ nhớ

Mỗi `malloc` trong hàm tạo có một `free` tương ứng. `freeObject` rẽ theo `kind`.

```{=latex}
\noindent
\begin{minipage}[t]{0.52\linewidth}
\vspace{0pt}
\begin{lstlisting}[language=C]
case OBJ_FUNCTION:
  freeReferenceList(obj->funcAttrs->paramList);
  freeType(obj->funcAttrs->returnType);
  freeScope(obj->funcAttrs->scope);
  free(obj->funcAttrs);
  break;
case OBJ_PARAMETER:
  freeType(obj->paramAttrs->type);
  free(obj->paramAttrs);
  break;
\end{lstlisting}
\end{minipage}\hfill
\begin{minipage}[t]{0.44\linewidth}
\vspace{0pt}
\centering
\begin{tikzpicture}[
  node distance=2.2mm,
  every node/.style={box, font=\scriptsize},
  arr/.style={-{Stealth[length=1.8mm]}}
]
  \node[fill=orange!20] (f) {free hàm};
  \node[fill=blue!8, below=of f] (r) {chỉ xoá nút paramList};
  \node[fill=green!12, below=of r] (s) {freeScope, rồi từng tên};
  \node[fill=yellow!25, below=of s] (p) {free tham số và kiểu};
  \draw[arr] (f) -- (r);
  \draw[arr] (r) -- (s);
  \draw[arr] (s) -- (p);
\end{tikzpicture}

{\footnotesize Hình: danh sách tham số bỏ nút trước; đối tượng tham số được giải phóng cùng scope.}
\end{minipage}
```

`cleanSymTab` giải phóng đối tượng chương trình, rồi danh sách toàn cục, rồi hai kiểu dùng chung `intType` và `charType`. Các hàm có sẵn nằm trong `globalObjectList`, không nằm trong scope của `PRG`, nên phải giải phóng riêng.

# Việc bài tập yêu cầu

Slide giao các tệp `Makefile`, `symtab.h`, `symtab.c`, `debug.h`, `debug.c` và `main.c`. Phần cần viết là các hàm còn `TODO` trong `symtab.c`: sao chép, so sánh và giải phóng kiểu; tạo và sao chép hằng; tạo từng loại đối tượng; giải phóng đối tượng, scope và danh sách; tìm tên trong một danh sách.

`main.c` và `debug.c` đã có sẵn. Chúng là chương trình kiểm tra: dựng bảng của `PRG` và in ra. Bài này dừng ở cấu trúc bảng ký hiệu. Việc duyệt cây cú pháp để tự điền bảng thuộc phần phân tích ngữ nghĩa tiếp theo.
