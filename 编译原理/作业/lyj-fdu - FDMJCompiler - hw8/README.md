# hw8: Translate with Class

> 20307130136 林琰钧

## 1. 要求

- 对包含class的FDMJ翻译成IR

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

- 改动：README.md, semant, temp, translate
- 注：把treep结构体里的true和false改成了t和f，避免IDE对关键字warning

## 3 实现

- method列表
  - 在构建method列表时，main method为首，class method跟随其后
  - 命名
    - main method名为main
    - 假设class名为c，c中有一个method名为m，则该class method名为c_m
  - 参数列表
    - main method的参数列表为空
    - 所有class method的参数列表中，第一个参数统一为t99，表示this，剩下的为定义的参数
- Unified Object Record
  - 起初，偏移表varoff和methoff为空，globaloff为0
  - 预处理时（transA_xxx_basic函数）
    - 每遇到一个var，如果varoff中没有此id，则记录映射id->globaloff到varoff，然后globaloff递增
    - 每遇到一个meth，如果methoff中没有此id，则记录映射id->globaloff到methoff，然后globaloff递增
  - 最终，globaloff为所有class的所有var和method的数量（var同名只算一次，meth同名只算一次），varoff和methoff记录相应var和meth的偏移量（所有偏移的单位都是int32）
- class主要有3种操作
  - new类：先新建一个temp，为其分配globaloff大小的空间，然后根据id遍历其vtbl和mtbl，进行必要的初始化
    - 由于在vtbl和mtbl中记录了A_varDecl，因此容易对变量进行初始化
    - 由于在mtbl中记录了method的类来源from，因此容易对方法m进行初始化为from_m以实现多态（多态在FDMJ里便从运行时提到了编译时）
  - 类变量：通过varoff找到var的位置
  - 类方法：通过methoff找到meth的位置，然后进行函数调用，传参数时需要额外传递obj的temp
- 关于数组的变动
  - 由于数组需要多存储一个长度字段，因此数组需要多malloc一个长度字段。malloc后返回第一个地址作为数组指针的值，把数组长度存在-1，这样便于之后取数组元素时下标不用再加1了
- 注意
  - 由int32变为int64，因此malloc会乘8
  - 由于LLVM的指针偏移是先add再inttoptr，因此偏移也乘8（决定不使用getelementptr，因为getelementptr的作用就是把LLVM的add和inttoptr缩减成一条语句，它严格限制一个是ptr一个是int，但按照我们IR+不区分ptr和int的设计，会有歧义，比如Binop(+, temp2, 1)不知道是指针偏移还是单纯加1，因为IR+里temp都是int...；而且，如果使用getelementptr的话，指针偏移会自动乘8，这个IR的翻译又不要8了，就不好做）
  - T_Name(label)和T_Label(label)都是包装label，但前者是exp后者是stm；T_Temp(temp)返回exp，包装temp
  - T_Mem(exp)返回exp，在翻译成IR时只起到一个表示作用
    - 在IR转换为机器语言时，T_Mem会翻译成load或store，因此用T_Mem的话能实现数组或类某位置的存取（比如数组e2偏移e3后取值到e1，Move(e1, Mem(Binop(+, e2, e3)))）
    - 不用T_Mem的话就能够实现指针的偏移并赋值（比如数组e2偏移e3后把指针存到e1，Move(e1, Binop(+, e2, e3))）。
    - 假设上述e2都是个temp，那我们翻译成LLVM时需要知道这个temp是指针类型并使用inttoptr才行
  - T_ExtCall是调用libsys的方法，T_Call是调用自定义的类方法（其第一个参数是m本身有点冗余了，因为第二个参数是c_m已经实现了多态）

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