# hw5: Type Checking without Class

> 20307130136 林琰钧

## 1. 要求

- 仅对FDMJ的main方法进行类型检查，暂时不考虑class

## 2. 项目结构

```plain
|_ tests/ 测试文件夹
	testx.c 写有转化为AST的FDMJ文件
	testx.fmj 写有FDMJ的文件
	...
checkast.c 对转化为AST的FDMJ进行类型检查
checkfmj.c 对FDMJ进行类型检查
env.c 符号表表项数据结构
env.h
fdmjast.c FDMJ抽象语法数据结构
fdmjast.h
lexer.lex 词法分析器，将FDMJ转换为tokens
Makefile 编译并测试代码
parser.yacc 语法分析器，将tokens转换为AST
prog1.h FDMJ转化为AST的函数声明（对应tests/texts.c）
README.md 本文件
semant.c 语义分析器，实现类型检查
semant.h
symbol.c 符号表数据结构，table的封装
symbol.h
table.c 抽象哈希表数据结构
table.h
types.c 类型数据结构
types.h
util.c 工具变量和函数的定义
util.h
```

- 已有：tests, fdmjast, lexer.lex, parser.yacc, prog1.h, util
- 改动：Makefile, README.md
- 新增：checkast.c, checkfmj.c, env, semant, symbol, table, types

## 3 实现

- 主要逻辑在semant.c中
- 首先遍历main函数的声明，检查并构建变量符号表venv
  - 检查初始化类型是否匹配
  - 检查是否重定义变量名
- 然后遍历main函数的语句，检查类型是否符合规范
  - 检查类型是否满足FDMJ约定的规则

## 4 运行

- 建立tests文件夹并
  - 编写testx.fmj文件，输入某个特定的FDMJ（如果只使用`make checkfmj`命令）
  - 编写testx.c文件，输入某个特定的FDMJ的AST（如果只使用`make checkast`命令）
- 在文件夹打开命令行输入
  - `make checkast`将会对tests文件夹里的所有.c文件做如下流程（也可以直接输入`make`）
    - 使用transA_Prog()对testx.c中的AST进行检查，将第一条报错信息输出为testx.checkast.output
  - `make checkfmj `将会对tests文件夹里的所有.fmj文件做如下流程
    - 将testx.fmj中的FDMJ使用yyparse()生成AST
    - 然后使用transA_Prog()对AST进行检查，将第一条报错信息输出为testx.checkfmj.output
  - `make clean`即可清除主文件夹和tests文件夹因编译和运行生成的文件