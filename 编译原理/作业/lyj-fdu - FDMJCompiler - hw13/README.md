# hw14: RegAlloc

> 20307130136 林琰钧

## 1. 要求

- 为原始的Arm汇编语言做寄存器分配，生成可执行的.s文件

## 2. 项目结构

```plain
|_ tests/ 测试文件夹
    testx.fmj 写有FDMJ的文件
    ...
armgen.c ARM指令选择器
armgen.h
assem.c 指令选择所需的数据结构
assem.h
assemblock.c 以基本块为单位做指令选择所需的数据结构
assemblock.h
bg.c block graph，用于对basic block做trace
bg.h
canon.c IR标准化器
canon.h
config.h 选择并配置LLVM或ARM环境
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
llvmgen.c LLVM指令选择器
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
regalloc.c ARM寄存器分配器
regalloc.h
semant.c 语义分析器，实现类型检查与翻译
semant.h
ssa.c LLVM静态单赋值器，将翻译出的LLVM IR转换为SSA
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

## 3 实现

- ARM中的寄存器分为

  - Caller-Saved（调用者保存）寄存器

    | 主要名称 | 别名 | 别名全称                              | 说明                     |
    | -------- | ---- | ------------------------------------- | ------------------------ |
    | r0-r3    |      |                                       | 存储函数参数、函数返回值 |
    | r12      | IP   | Intra-Procedure-call scratch register | 临时存储寄存器           |
    | r14      | LR   | Link Register                         | 返回地址寄存器           |

    - r0-r3和ip在调用函数前要保存（作为def），因为被调用的函数可能修改
    - lr在开头要保存（入栈），在结尾要使用（出栈为pc）

  - Callee-Saved（被调用者保存）寄存器

    | 主要名称 | 别名 | 别名全称        | 说明                                 |
    | -------- | ---- | --------------- | ------------------------------------ |
    | r4-r10   |      |                 | 存储临时数据、中间计算结果和局部变量 |
    | r11      | FP   | Frame Pointer   | 帧指针                               |
    | r13      | SP   | Stack Pointer   | 栈指针                               |
    | r15      | PC   | Program Counter | 程序计数器                           |

    - r4-r10在开头要保存（入栈），在结尾要恢复（出栈）
    - fp不能用于其他用途，在开头要保存（入栈），在结尾要恢复（出栈）
    - sp不能用于其他用途，在函数返回时通过pop指令恢复
    - pc不能用于其他用途，在函数返回时通过出栈lr恢复

  - N/A（不适用）寄存器

    | 主要名称 | 别名 | 别名全称                | 说明           |
    | -------- | ---- | ----------------------- | -------------- |
    | CPSR     | PSR  | Program Status Register | 程序状态寄存器 |

- 寄存器分配的思路为

  - 约定：

    - 将r0-r9作为简化寄存器（simplify的着色）
    - 将r10, ip(r12), lr(r14)作为溢出寄存器（spill的着色）

  - 流程：

    ![regalloc](assets/regalloc.png)

    - 构造（build）：通过活跃分析生成冲突图，结点代表临时变量，边代表冲突（同时活跃，或其他约束，导致不能分配同一个寄存器）；将可用寄存器划分为简化寄存器和溢出寄存器，分别用于简化和溢出的着色；将所有可用寄存器着色为本身，以便那些本身就是可用寄存器的临时变量在之后的流程保持不变（比如在ARM中r0~r3用于函数的前4个参数传递）
    - 简化（simplify）：不断从图中删除未着色、低度数的结点，推入简化结点栈。低度数指目前结点的度小于简化寄存器数，这能够保证在后续步骤重新加入该结点时一定有颜色可着。
    - 潜在溢出（potential_spill）：当简化步骤无法进行时，尝试从图中找一个未着色的结点删除，推入溢出结点栈。如果能找到，则重新进行简化阶段，否则进行着色阶段。
    - 着色（color）：首先，不断从简化结点栈弹出结点，重新加入图中，并选择不与邻居冲突的简化寄存器着色；然后，不断遍历溢出结点栈，每次选择一个假溢出的结点重新加入图中，假溢出指可以找到一个不与邻居冲突的简化寄存器着色；最后，如果溢出节点栈还有结点，说明是真溢出，则为每个结点在栈中预留一块空间，留以后续处理。
    - 调整（adjust）：如果存在真溢出结点，则偏移sp为其预留空间；然后，遍历每条指令，如果存在颜色映射，则将其替换为映射到的简化寄存器；如果不存在颜色映射（真溢出），则分配一个溢出寄存器r，若其为dst，则将值存入r，然后将r的值保存到栈帧，若其为src，则从栈帧中取出值到r，然后使用r，该条指令结束后释放r。

- 为了方便起见

  - 程序开始时push {r4, r5, r6, r7, r8, r9, r10, fp, lr}

  - 程序结束时pop {r4, r5, r6, r7, r8, r9, r10, fp, pc}

  - 因此栈帧布局如下：

    ```text
    +------+
    +  r4  + <- fp
    +------+
    + .... +
    +------+
    +  r10 +
    +------+
    +  fp  +
    +------+
    +  lr  + (fp - 32)
    +------+
    +spill1+
    +------+
    + .... +
    +------+
    +spilln+ <- sp (begin)
    +------+ |
    + .... + | function call, sp move down
    +------+ |
             V
    ```

## 4 运行

- 建立`tests`文件夹并编写`testx.fmj`文件，输入某个特定的FDMJ
  - 支持libsysy中的putint, putch, putarray, getint, getch, getarray, starttime, stoptime
  - 支持malloc（汇编时自动生成，程序中当然不能出现）
  - 请自行检查是否满足语法、是否有死循环等等
- 在`config.h`中选择编译器目标机器环境
  - ARM：#define ARM_ENV，不#define LLVM_ENV
  - LLVM：#define LLVM_ENV，不#define ARM_ENV
- 在文件夹打开命令行
  - ARM环境：
    - `make comps `将会对tests文件夹里的所有.fmj文件做如下流程
      - 用lex和yacc模块【DIY】将testx.fmj中的FDMJ生成AST
      - 用semant模块【DIY】对AST进行检查，将第一条报错信息输出为testx.s.output并终止程序
      - 用translate模块【DIY】在类型检查的同时生成Tiger IR+树（IR Trees）
      - 对每个IR树中的method做如下流程
        - 用canon模块【已给】对Tiger IR+线性化（linearize），然后拆分成一系列Tiger IR+基本块（basic block），然后对基本块进行重排（trace）变成一串语句，然后重新分解为基本块
        - 用armgen模块【DIY】以Tiger IR+基本块为单位将Tiger IR+指令选择为ARM基本块同时加入起始块
        - 用bg模块【已给+DIY】将一系列ARM基本块生成ARM基本块图（basic block graph）同时做死代码删除
        - 用assemblock模块【已给】对ARM基本块进行重排（trace），然后加入函数开头和结尾
        - 用regalloc模块【已给+DIY】进行ARM的寄存器分配
        - 用assem模块【已给】输出testx.s
      - debug信息会生成在testx.s.output中
    - `make runs`将会对tests文件夹下所有的testx.fmj文件先进行编译生成testx.s文件，然后与libsysy.s进行link生成testx.s.out文件，然后执行qemu-arm运行
  - LLVM环境：
    - `make compll`将会对tests文件夹里的所有.fmj文件做如下流程
      - 用lex和yacc模块【DIY】将testx.fmj中的FDMJ生成AST
      - 用semant模块【DIY】对AST进行检查，将第一条报错信息输出为testx.ll.output并终止程序
      - 用translate模块【DIY】在类型检查的同时生成Tiger IR+树（IR Trees）
      - 对每个IR树中的method做如下流程
        - 用canon模块【已给】对Tiger IR+线性化（linearize），然后拆分成一系列Tiger IR+基本块（basic block），然后对基本块进行重排（trace）变成一串语句，然后重新分解为基本块
        - 用llvmgen模块【DIY】以Tiger IR+基本块为单位将Tiger IR+指令选择为LLVM IR基本块同时加入起始块
        - 用bg模块【已给+DIY】将一系列LLVM IR基本块生成LLVM IR基本块图（basic block graph）同时做死代码删除
        - 用ssa模块【DIY】将LLVM IR基本块图中原始的LLVM IR转换为一系列SSA形式的LLVM IR基本块
        - 用assemblock模块【已给】对LLVM IR基本块进行重排（trace），然后加入函数开头和结尾
        - 用assem模块【已给】输出textx.ll
      - debug信息会生成在testx.ll.output中
    - `make runll`将会对tests文件夹下所有的testx.fmj文件先进行编译生成testx.ll文件，然后与libsysy.ll进行link生成testx.ll.ll文件，然后执行lli运行
  - `make clean`即可清除主文件夹和tests文件夹因编译和运行生成的文件

