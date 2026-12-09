# hw12: SSA

> 20307130136 林琰钧

## 1. 要求

- 以Tiger IR+基本块为单位将Tiger IR+指令选择为LLVM IR基本块后，将一系列LLVM IR基本块生成LLVM IR基本块图，然后将其中原始的LLVM IR转换为一系列SSA形式的LLVM IR基本块，最后对这些基本块进行重排生成可运行的.ll文件

## 2. 项目结构

```plain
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

## 3 实现

- 在bg.c中加入死代码删除的逻辑，以免SSA从起始结点开始遍历的时候遍历不到那些死结点导致错误。所谓死代码，就是那些没有前驱的结点（除了起始节点以外），这可能是由于fmj中在return或break语句之后还写了其他语句，因此在拆分为basic block的过程中产生新label导致的，变成了没有前驱的死结点
  - 方法是在create_bg末尾一直遍历，每次遇到除了开始结点以外没前驱的就删掉其出边及其本身（图结点会越来越少），当图结点不变时就是结束，这样就做到了死代码删除
- SSA主要逻辑在ssa.c中，其中的算法参考虎书10、17、18、19，流程如下：
  - init：初始化全局变量
    - 以图结点的mykey做索引，初始化图数组cfg，这样方便拓扑排序记录图结点的次序到sorted数组；以图结点的label做索引，初始化图哈希表benv，这样以后label就可以视为图结点，便于labellist进行集合交并补操作
    - 记录每个变量到数组var中，方便后续对变量进行遍历
    - 此外，还有大量S_table形式的全局变量用来记录必要的信息
    - 确定每个结点的def和use时需要注意：
      - 在llvmgen之后bg之前，会插入一个dummy结点，其中有唯一一条语句是跳转到下一个block，这样传入的参数可以视为在该结点def，同时避免第一个结点有前驱的问题（防止函数一上来就while循环，LLVM报第一个block不能有前驱错误） 
      - 由于书里做liveness时，每个结点是一条语句，而这里的每个结点是多条语句，因此新增一个有关use的规则：如果block内的某个变量在use之前def了，就不算use（避免像icmp这样产生的只在一个block中存在的临时变量） 
  - topo_sort：对输入的有环图cfg进行类拓扑排序，以便优化后续大部分算法的效率
    - 算法详见虎书ch-17.4.3
  - liveness：对各block进行活跃分析，确定in和out，以辅助insert_phi
    - 算法详见虎书ch-10.1.1
    - 这里使用了拓扑排序的结果，自底向上遍历结点，可以显著地加快算法的收敛过程
  - find_dom：计算必经结点（dominator, dom），以辅助find_idom
    - 算法详见虎书ch-18.1.1
    - 这里使用了拓扑排序的结果，自顶向下遍历结点，可以显著地加快算法的收敛过程
  - find_idom：计算直接必经结点（intermidiate dominator, idom）与必经结点树（idom_tree），以辅助find_df
    - 算法详见虎书ch-18.1.2
    - idom利用其3条性质计算，计算idom时反向引用即可得出idom_tree
  - find_df：计算必经结点边界，以辅助insert_phi
    - 算法详见虎书ch-19.1.2
  - insert_phi：插入phi函数
    - 算法详见虎书ch-19.1.3（算法倒2行应改成$A_{orig}[Y]$）
    - 必经结点边界标准：只要结点x包含某个变量a的一个定值，则x的必经结点边界中的任何结点z都需要有一个a的phi函数。修正：还要判断，如果结点n插入a的phi，那么在结点n中a是live in的（否则会插入大量无关的临时变量，LLVM报向前引用错误）
  - rename_var：重命名变量
    - 算法详见虎书ch-19.1.4
    - 有个区别是直接使用stack数组存temp的list即可，每次new一个temp，无需count编号；同时，为了防止栈内的变量找不到，用repo存temp的list，在stack进行push的时也push，但永远不pop

## 4 运行

- 建立tests文件夹并编写testx.fmj文件，输入某个特定的FDMJ
  - 支持libsysy中的putint, putch, putarray, getint, getch, getarray, starttime, stoptime
  - 支持malloc
  - 自行确认程序没有死循环、数组不要越界
- 打开Makefile，填入本机的clang+llvm版本。我这里是14，所以如下：
  - CLANG = @clang-14
  - LLVMLINK = llvm-link-14
  - LLI = lli-14
- 在文件夹打开命令行输入
  - `make compile `将会对tests文件夹里的所有.fmj文件做如下流程（也可以直接输入`make`）
    - 用lex和yacc模块【DIY】将testx.fmj中的FDMJ生成AST
    - 用semant模块【DIY】对AST进行检查，将第一条报错信息输出为testx.output并终止程序
    - 用translate模块【DIY】在类型检查的同时生成Tiger IR+树（IR Trees）
    - 对每个IR树中的method做如下流程
      - 用canon模块【已给】对Tiger IR+线性化（linearize），然后拆分成一系列Tiger IR+基本块（basic block）
      - 用llvmgen模块【DIY】以Tiger IR+基本块为单位将Tiger IR+指令选择为LLVM IR基本块同时加入起始块
      - 用bg模块【已给+DIY】将一系列LLVM IR基本块生成LLVM IR基本块图（basic block graph）同时做死代码删除
      - 用ssa模块【DIY】将LLVM IR基本块图中原始的LLVM IR转换为一系列SSA形式的LLVM IR基本块
      - 用assemblock模块【已给】对LLVM IR基本块进行重排（trace），然后加入函数开头和结尾并输出为textx.ll
    - debug信息会生成在testx.output中
  - `make run`将会对Makfile中手动指定的`RUNNABLE_LL `所来源的.fmj文件先进行编译生成该文件，然后与libsysy.ll进行link生成.ll.ll文件，然后执行lli运行
  - `make runall`将会对tests文件夹下所有的.fmj文件先进行编译生成.ll文件，然后与libsysy.ll进行link生成.ll.ll文件，然后执行lli运行
  - `make clean`即可清除主文件夹和tests文件夹因编译和运行生成的文件