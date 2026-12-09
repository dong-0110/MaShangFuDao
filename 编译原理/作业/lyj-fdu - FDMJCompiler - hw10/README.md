# hw10: Tiling

> 20307130136 林琰钧

## 1. 要求

- 使用老师的代码，对Tiger IR+做linearize，然后生成Tiger IR+的basic block
- 基于自编的tiling规则，以Tiger IR+的basic block为单位做instruction selection生成LLVM IR的basic block（注意：需要llvm14版本以上以支持ptr；尚未做SSA）
- 使用老师的代码，对一系列LLVM IR的basic block做trace生成LLVM IR指令流
- 注意：老师目前给的控制流和数据流的分析是为了ARM指令的寄存器分配，LLVM不需要，因此不做

## 2. 项目结构

```plain
|_ img/ README.md所引用的图片
    ...
|_ tests/ 测试文件夹
    testx.fmj 写有FDMJ的文件
    ...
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

## 3 实现

按照如下最终的tiling规则进行LLVM IR的指令选择

![tiling_Sheet1](img/tiling_Sheet1.png)

## 4 运行

- 建立tests文件夹并编写testx.fmj文件，输入某个特定的FDMJ
- 在文件夹打开命令行输入
  - `make compile `将会对tests文件夹里的所有.fmj文件做如下流程（也可以直接输入`make`）
    - 用lex和yacc模块【DIY】将testx.fmj中的FDMJ生成AST
    - 用semant模块【DIY】对AST进行检查，将第一条报错信息输出为testx.output并终止程序；用translate模块【DIY】在类型检查的同时生成Tiger IR+树（IR Trees）
    - 对每个IR树中的method做如下流程
      - 用canon模块【已给】对Tiger IR+线性化（linearize），然后拆分成一些列基本块（basic block）
      - 用llvmgen模块【DIY】以基本块为单位将Tiger IR+指令选择为LLVM IR
      - 用assemblock模块【已给】对指令选择后的基本块进行重排（trace），然后输出为textx.ll
    - 老师所要求生成的debug信息都会在testx.output中
  - `make run`将会对Makfile中手动指定的`RUNNABLE_LL `执行lli运行，目前没有做SSA（下个hw在llvmgen和assemblock之间做），要手动检查该文件是否可以运行
  - `make clean`即可清除主文件夹和tests文件夹因编译和运行生成的文件