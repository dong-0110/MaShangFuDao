# hw3: Lex Parse FDMJ-SLP

> 20307130136 林琰钧

## 1.1 要求

- 基于Lex实现词法分析器，将FDMJ-SLP分解为tokens（lexer.lex）
- 基于Yacc实现语法分析器，将tokens组装为AST（paser.yacc）

## 1.2 项目结构

```plain
|_ tests/ 测试文件夹
  test1.exp 期望得到的输出（暂时没用）
  test1.fdmj 写有FDMJ-SLP的文件
  ...
fdmjast.c FDMJ抽象语法数据结构
fdmjast.h
lexer.lex 词法分析器，将FDMJ-SLP转换为tokens
main.c 读入FDMJ-SLP，然后parse为AST，最后重新print为SLP
Makefile 编译并测试代码
parser.yacc 语法分析器，将tokens转换为AST
printast.c 解释器，将AST转换为SLP打印输出
printast.h
README.md 本文件
util.c 工具变量和函数的定义
util.h
```

- 已有：tests, fdmjast, printast, util
- 新增：lexer.lex, main.c, Makefile, paser.yacc, README.md

## 1.3 实现

类似hw2的实现流程。不同的是：使用FDMJ-SLP的语法；Lex引入了状态转移（支持注释）；Lex和Yacc共同维护了各个AST结点的位置。

## 1.4 运行

- 建立tests文件夹并
  - 编写testx.fdmj文件，输入某个特定的SLP
  - 本hw不需要编写testx.exp文件，因为AST不唯一
- 在文件夹打开命令行输入
  - `make `将会对tests文件夹里的所有.fdmj文件做如下流程
    - 将testx.fdmj中的SLP使用yyparse()生成AST，然后使用printast()生成SLP输出为testx.output
    - 将testx.output中的SLP使用yyparse()生成AST，然后使用printast()生成SLP输出为testx.re.output
    - 比对testx.output和testx.re.output的内容是否相同
  - `make debug`将会输出`y.output`，用于对.yacc文件进行debug
  - `make clean`即可清除主文件夹和tests文件夹因编译和运行生成的文件