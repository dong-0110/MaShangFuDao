# hw7: Translate without Class

> 20307130136 林琰钧

## 1. 要求

- 将FDMJ翻译成IR，暂时不考虑类

## 2. 项目结构

```plain
|_ tests/ 测试文件夹
    testx.c 写有转化为AST的FDMJ文件
    testx.fmj 写有FDMJ的文件
    ...
env.c 符号表表项数据结构
env.h
fdmjast.c FDMJ抽象语法数据结构
fdmjast.h
lexer.lex 词法分析器，将FDMJ转换为tokens
Makefile 编译并测试代码
parser.yacc 语法分析器，将tokens转换为AST
pr_tree_readable.c 打印IR
pr_tree_readable.h
prog1.h FDMJ转化为AST的函数声明（对应tests/texts.c）
README.md 本文件
semant.c 语义分析器，实现类型检查与翻译
semant.h
symbol.c 符号表数据结构，table的封装
symbol.h
table.c 抽象哈希表数据结构
table.h
temp.c 用于生成IR中的寄存器与标记编号
temp.h
testast.c 对转化为AST的FDMJ进行类型检查和翻译
testfmj.c 对FDMJ进行类型检查和翻译
translate.c 将ast翻译成IR
translate.h
treep.c IR树抽象数据结构
treep.h
types.c 类型数据结构
types.h
util.c 工具变量和函数的定义
util.h
```

- 删除：checkast.c, checkfmj.c
- 新增：
  - 提供：pr_tree_readable, temp, treep
  - 自建：translate, testast.c, testfmj.c
- 改动：env, Makefile, README.md, semant
- 注：把treep结构体里的true和false改成了t和f，避免关键字

## 3 实现

## 3.1 策略

一边做类型检查一边翻译
- 类型检查在transXXX的函数体，即为hw5&hw6的实现（semant）
- 翻译在transXXX的return部分，通过调用专用的翻译函数实现（translate）

## 3.2 数据结构

- 按照虎书上的描述，设计Tr_exp，用以将semant和translate模块解耦合（translate）
  - Ex代表有返回值的exp，包装了T_exp
  - Nx代表无返回值的stm，包装了T_stm
  - Cx代表条件语句，包装了T_stm，以及真假label的两个patchList
- 用Tr_Ex, Tr_Nx, Tr_Cx将T_exp, T_stm, Cx包装为Tr_exp（translate）
- 用unEx, unNx, unCx将Tr_exp转换为T_exp, T_stm, Cx，即实现3类Tr_exp的相互转换（translate）
  - unEx
    - Tr_ex直接返回其中的T_exp
    - Tr_nx用T_Escq返回0，这是自定义的返回值，没有实际意义
    - Tr_cx会填充patchList，并利用T_Escq根据真假label返回1或0
  - unNx
    - Ex用T_Exp包装其中的T_exp返回
    - Tr_nx直接返回其中的T_stm
    - Tr_cx会填充patchList，并根据真假label将一个临时变量赋值为1或0，没有实际意义
  - unCx
    - Tr_ex用T_Cjump根据其中的T_exp是否等于0占位真假patchList返回Cx
    - Tr_nx无法包装为Cx，会报错
    - Tr_cx直接返回其中的Cx

## 3.3 细节

- 本次翻译不考虑class，关键在于运算、赋值、条件、数组四部分（translate）
- 运算

  - 算术运算（+, -, ...）：包装成T_Binop，返回Tr_Ex
  - 比较运算（>, <, ...）：包装成T_Cjump，其中真假label的patchList待填充，返回Tr_Cx
  - or：填充第一个Exp的false label为next，将两个Exp的true label给join起来待填充，第二个Exp的false label也待填充，返回Tr_Cx
  - and：填充第一个Exp的true label为next，将两个Exp的false label给join起来待填充，第二个Exp的true label也待填充，返回Tr_Cx
  - 取反运算：使用unCx获得一个Cx，交换其真假label的patchList，返回Tr_Cx
- 赋值：

  - 使用unEx获得一个T_exp然后赋值
- 条件

  - if

    - 使用unCx获得一个Cx，然后对patchList进行填充，据是否有else返回不同的语句

  - while

    - 使用unCx获得一个Cx，然后对patchList进行填充，据是否有loop返回不同的语句
    - 在semant模块中会维护whiletests和whileends两个标签栈，以检查continue和break是否在while中
- 数组
  - 初始化：int[] a={ConstList}
    - 调用malloc分配空间，然后通过计算偏移并取Mem为某位置赋值
  - 赋值：a[]={expList}，a=new int[exp]
    - 同上
  - 存储：exp[exp]
    - 通过计算偏移并取Mem获取某位置

## 4 运行

- 建立tests文件夹并
  - 编写testx.fmj文件，输入某个特定的FDMJ（如果只使用`make testfmj`命令）
  - 编写testx.c文件，输入某个特定的FDMJ的AST（如果只使用`make testast`命令）
- 在文件夹打开命令行输入
  - `make testast`将会对tests文件夹里的所有.c文件做如下流程（也可以直接输入`make`）
    - 用semant模块对testx.c中的AST进行检查，将第一条报错信息输出为testx.testast.output并终止程序
    - 用translate模块在类型检查的同时生成IR树
    - 将IR树打印输出为testx.testast.output
  - `make testfmj `将会对tests文件夹里的所有.fmj文件做如下流程
    - 用lex和yacc将testx.fmj中的FDMJ生成AST
    - 用semant模块对AST进行检查，将第一条报错信息输出为testx.testfmj.output并终止程序
    - 用translate模块在类型检查的同时生成IR树
    - 将IR树打印输出为testx.testfmj.output
  - `make clean`即可清除主文件夹和tests文件夹因编译和运行生成的文件