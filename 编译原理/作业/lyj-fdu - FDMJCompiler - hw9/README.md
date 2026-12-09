# hw9: Canonicalize

> 20307130136 林琰钧

## 1. 要求

- 运行老师的canon代码，将IR标准化

## 2. 项目结构

```plain
|_ tests/ 测试文件夹
    testx.c 写有转化为AST的FDMJ文件
    testx.fmj 写有FDMJ的文件
    ...
canon.c IR标准化器
canon.h
env.c 符号表表项数据结构
env.h
fdmjast.c FDMJ抽象语法数据结构
fdmjast.h
lexer.lex 词法分析器，将FDMJ转换为tokens
Makefile 编译并测试代码
parser.yacc 语法分析器，将tokens转换为AST
pr_linearized.c 打印IR线性化的结果
pr_linearized.h
pr_tree_readable.c 打印IR(可读性强)
pr_tree_readable.h
printtreep.c 打印IR
printtreep.h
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

- 新增（已给）：canon, pr_linearized, printtreep
- 改动：README.md, testast.c, testfmj.c
- 注：把treep结构体里的true和false改成了t和f，避免IDE对关键字warning

## 3 实现

- 调用老师给的标准化接口并输出

## 4 运行

- 建立tests文件夹并
  - 编写testx.fmj文件，输入某个特定的FDMJ（如果只使用`make testfmj`命令）
  - 编写testx.c文件，输入某个特定的FDMJ的AST（如果只使用`make testast`命令）
- 在文件夹打开命令行输入
  - `make testfmj `将会对tests文件夹里的所有.fmj文件做如下流程（也可以直接输入`make`）
    - 用lex和yacc将testx.fmj中的FDMJ生成AST
    - 用semant模块对AST进行检查，将第一条报错信息输出为testx.testfmj.output并终止程序
    - 用translate模块在类型检查的同时生成IR树
    - 将IR树及其标准化打印输出为testx.testast.output
  - `make testast`将会对tests文件夹里的所有.c文件做如下流程
    - 用semant模块对testx.c中的AST进行检查，将第一条报错信息输出为testx.testast.output并终止程序
    - 用translate模块在类型检查的同时生成IR树
    - 将IR树及其标准化打印输出为testx.testast.output
  - `make clean`即可清除主文件夹和tests文件夹因编译和运行生成的文件