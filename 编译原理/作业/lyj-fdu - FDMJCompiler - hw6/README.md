# hw6: Type Checking with Class

> 20307130136 林琰钧

## 1. 要求

- 对包含class的FDMJ进行类型检查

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

- 改动：env, README.md, semant, symbol, table

## 3 实现

### 3.1 数据结构

- Ty_ty会用到以下3种（type.h）
  - Ty_int：变量类型是整型，Ty_Int()
  - Ty_array：变量类型是整型数组，Ty_Array(Ty_Int())
  - Ty_name：变量类型是名为class_id的类，Ty_Name(class_id, NULL)
- S_table中存储S_symbol到E_enventry的映射，E_enventry有以下3种（env.h）
  - E_varEntry：变量或常量声明
    - vd：A_varDecl类型，用于继承时如果发生重定义错误时输出pos
    - ty：Ty_ty类型，用于标识其类型，可能是Ty_int或Ty_array或Ty_name
  - E_classEntry：类声明
    - cd：A_classDecl类型，用于检测到循环时输出pos
    - fa：S_symbol类型，用于记录父类名
    - status：E_status类型，用于环检测
    - vtbl：S_table类型，用于存储类的变量声明
    - mtbl：S_table类型，用于存储类的方法声明
  - E_methodEntry：方法声明
    - md：A_methodDecl类型，用于继承时如果发生重定义错误时输出pos
    - from：S_symbol类型，用于记录方法的来源类名
    - ret：Ty_ty类型，用于标识返回值类型，可能是Ty_int或Ty_array或Ty_name
    - fl：Ty_fieldList类型，用于存储方法参数列表类型，由Ty_fieldList(Ty_field(var_id, var_ty), Ty_fieldList(…))构成
- 每个S_table中存储的只能是E_enventry的3种类型之一（semant.c）
  - cenv：类环境（class environment）
    - class_id →  E_classEntry
    - vtbl：类变量环境（variable environment）
      - var_id →  E_varEntry
    - mtbl：类方法环境（method environment）
      - meth_id →  E_methodEntry
  - venv：变量环境（variable environment）
    - var_id →  E_varEntry

### 3.2 代码流程

主要在semant.c中

1. 初始阶段：初始化静态全局变量（静态是为了仅在本文件中使用，全局是为了函数少传些参数）
   1. cenv：类环境
   2. venv：变量环境
   3. MAIN_CLASS：一个dummy class的名字，是所有没有extend的类的父类
   4. cur_class_id：目前正在检查的类名，在类型检查阶段使用
   5. cur_method_id：目前正在检查的方法名，在类型检查阶段使用
2. 预处理阶段：检查并建立cenv
   1. 遍历类：
      - 记录extend关系
      - 检查类变量与方法是否重定义
      - 记录类变量与方法到cenv
   2. 遍历类：查看是否有父类，如果有，先递归做父类，然后将父类变量与方法复制到子类
      - 能够检查extend关系是否有循环
      - 如果变量与父类中的同名，报错重定义
      - 如果方法与父类中的同名，检查签名是否相同(返回值和参数列表类型)，若不同则报错
3. 类型检查阶段：检查类和主方法
   1. 遍历类：
      - 检查类变量
      - 检查类方法
   2. 检查主方法
   3. 遍历方法时会遇到变量声明、stm和exp，需要特别注意
      - 每次进入一个方法S_beginScope(venv)，检查退出后S_endScope(venv)
      - 类变量、方法变量（包括方法的参数），都不能重定义
      - 检查类型为class的变量时，需要查询cenv看这个class是否存在
      - 赋值给类型为class的变量时，需要检查是否为其本身或其子类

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