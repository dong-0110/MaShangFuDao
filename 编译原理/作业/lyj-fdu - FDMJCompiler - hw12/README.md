# hw13: ARM

> 20307130136 林琰钧

## 1. 要求

- 为Tiger IR+做Arm汇编语言的指令选择

## 2. 项目结构

```plain
|_ tests/ 测试文件夹
    testx.fmj 写有FDMJ的文件
    ...
armgen.c 将Tiger IR+变为Arm汇编语言
armgen.h
assem.c 指令选择所需的数据结构
assem.h
assemblock.c 以基本块为单位做指令选择所需的数据结构
assemblock.h
bg.c block graph，用于对basic block做trace
bg.h
canon.c IR标准化器
canon.h
env.c 符号表表项数据结构
env.h
fdmjast.c FDMJ抽象语法数据结构
fdmjast.h
flowgraph.c 控制流分析器
flowgraph.h
frame.c 寄存器与栈帧相关
frame.h
graph.c 流图所需的数据结构
graph.h
ig.c Interference Graph
ig.h
lexer.lex 词法分析器，将FDMJ转换为tokens
liveness.c 数据流分析器
liveness.h
llvmgen.c 将Tiger IR+变为LLVM IR
llvmgen.h
Makefile 编译并测试代码
parser.yacc 语法分析器，将tokens转换为AST
pr_linearized.c 打印IR线性化的结果
pr_linearized.h
pr_tree_readable.c 打印IR(可读性强)
pr_tree_readable.h
printast.c 打印AST为FMJ
printast.h
printtreep.c 打印IR
printtreep.h
README.md 本文件
semant.c 语义分析器，实现类型检查与翻译
semant.h
ssa.c 静态单赋值，将翻译出的LLVM IR转换为SSA
ssa.h
symbol.c 符号表数据结构，table的封装
symbol.h
table.c 抽象哈希表数据结构
table.h
temp.c 用于生成IR中的寄存器与标记编号
temp.h
testfmj.c 编译fmj文件
translate.c 将ast翻译成IR
translate.h
treep.c IR树抽象数据结构
treep.h
types.c 类型数据结构
types.h
util.c 工具变量和函数的定义
util.h
y.tab.h parser.yacc生成的头文件
```

- 注：把treep结构体里的true和false改成了t和f，避免IDE对关键字warning

- 切换LLVM到ARM需要修改如下文件

  - Makefile：

    - LLVM是：

      ```makefile
      $(TESTCASE_DIR)/%.output: testfmj.out
      	@echo COMPILE $*
      	@-./$< $(patsubst %.output, %.ll, $@) < $(patsubst %.output, %.fmj, $@) > $@
      ```

    - ARM是：

      ```makefile
      $(TESTCASE_DIR)/%.output: testfmj.out
      	@echo COMPILE $*
      	@-./$< $(patsubst %.output, %.s, $@) < $(patsubst %.output, %.fmj, $@) > $@
      ```

  - testfmj.c：LLVM则#define LLVM不#define ARM，ARM则#define ARM不#define LLVM

  - translate.c中的`ARCH_SIZE `：LLVM是8，ARM是4

## 3 实现

按照如下的tiling规则进行ARM汇编语言的指令选择，代码位于armgen中

![tiling_Sheet1](assets/tiling_Sheet1.png)

## 4 运行

- 建立tests文件夹并编写testx.fmj文件，输入某个特定的FDMJ
  - 支持libsysy中的putint, putch, putarray, getint, getch, getarray, starttime, stoptime
  - 支持malloc
- 在文件夹打开命令行输入
  - `make compile `将会对tests文件夹里的所有.fmj文件做如下流程（也可以直接输入`make`）
    - 用lex和yacc模块【DIY】将testx.fmj中的FDMJ生成AST
    - 用semant模块【DIY】对AST进行检查，将第一条报错信息输出为testx.output并终止程序
    - 用translate模块【DIY】在类型检查的同时生成Tiger IR+树（IR Trees）
    - 对每个IR树中的method做如下流程
      - 用canon模块【已给】对Tiger IR+线性化（linearize），然后拆分成一系列Tiger IR+基本块（basic block），然后对基本块进行重排（trace）变成一串语句，然后重新分解为基本块
      - 用armgen模块【DIY】以Tiger IR+基本块为单位将Tiger IR+指令选择为ARM基本块同时加入起始块
      - 用bg模块【已给+DIY】将一系列ARM基本块生成ARM基本块图（basic block graph）同时做死代码删除
      - 用flowgraph模块【已给】进行指令流分析生成流图（flow graph）
      - 用liveness模块【已给】和ig模块进行数据流分析，先后生成活跃图（liveness graph）和冲突图（interference graph）
      - 用assemblock模块【已给】对ARM基本块进行重排（trace），然后加入函数开头和结尾并输出为textx.s
    - debug信息会生成在testx.output中
  - `make clean`即可清除主文件夹和tests文件夹因编译和运行生成的文件