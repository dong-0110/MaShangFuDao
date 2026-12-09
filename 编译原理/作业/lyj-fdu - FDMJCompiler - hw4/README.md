# hw4: Lex Parse FDMJ

> 20307130136 林琰钧

## 1.1 要求

- 基于Lex实现词法分析器，将FDMJ分解为tokens（lexer.lex）
- 基于Yacc实现语法分析器，将tokens组装为AST（paser.yacc）

## 1.2 项目结构

```plain
|_ tests/ 测试文件夹
  testx.fmj 写有FDMJ的文件
  ...
fdmjast.c FDMJ抽象语法数据结构
fdmjast.h
lexer.lex 词法分析器，将FDMJ转换为tokens
main.c 读入FDMJ-SLP，然后parse为AST，最后重新print为SLP
Makefile 编译并测试代码
parser.yacc 语法分析器，将tokens转换为AST
printast.c 解释器，将AST转换为SLP打印输出
printast.h
README.md 本文件
util.c 工具变量和函数的定义
util.h
```

- 已有：tests, fdmjast, main.c, Makefile, printast, util
- 改动：lexer.lex, parser.yacc, README,md

## 1.3 实现

类似hw3的实现流程。不同的是：使用FDMJ的整个语法。

## 1.4 运行

- 建立tests文件夹并
  - 编写testx.fmj文件，输入某个特定的SLP
- 在文件夹打开命令行输入
  - `make `将会对tests文件夹里的所有.fmj文件做如下流程
    - 将testx.fmj中的SLP使用yyparse()生成AST，然后使用printast()生成SLP输出为testx.output
    - 将testx.output中的SLP使用yyparse()生成AST，然后使用printast()生成SLP输出为testx.re.output
    - 比对testx.output和testx.re.output的内容是否相同
  - `make debug`将会输出`y.output`，用于对.yacc文件进行debug
  - `make clean`即可清除主文件夹和tests文件夹因编译和运行生成的文件