# ARM

[TOC]

# ARM用到的寄存器

## Caller-Saved（调用者保存）寄存器

| 主要名称 | 别名 | 别名全称      | 说明                     |
| -------- | ---- | ------------- | ------------------------ |
| r0-r3    |      |               | 存储函数参数、函数返回值 |
| r14      | LR   | Link Register | 返回地址寄存器           |

- lr在进入函数时要保存入return_temp，返回时bl return_temp，不用恢复lr

## Callee-Saved（被调用者保存）寄存器

| 主要名称 | 别名 | 别名全称        | 说明                                 |
| -------- | ---- | --------------- | ------------------------------------ |
| r4-r10   |      |                 | 存储临时数据、中间计算结果和局部变量 |
| r11      | FP   | Frame Pointer   | 帧指针                               |
| r13      | SP   | Stack Pointer   | 栈指针                               |
| r15      | PC   | Program Counter | 程序计数器                           |

- fp, sp, pc不能用于其他用途，在函数返回时要恢复

## N/A（不适用）寄存器

| 主要名称 | 别名 | 别名全称                              | 说明           |
| -------- | ---- | ------------------------------------- | -------------- |
| r12      | IP   | Intra-Procedure-call scratch register | 临时存储寄存器 |
| CPSR     | PSR  | Program Status Register               | 程序状态寄存器 |

# ARM栈帧

某函数调用前后的栈帧分配如下：

```assembly
[1] push	{fp}
相当于
str fp, [sp, #-4]! @ 先把上一个fp放入sp-4，再更新sp为sp-4
[2] mov	fp, sp @ fp指向static-link，即上一个fp的位置
… @ 获取参数
[3] mov return_temp, lr @ 存储返回地址
… @ 函数内容
[4] mov	 sp, fp @ sp指向static-link，即上一个fp的位置
[5] pop	{fp}
相当于
ldr fp, [sp], #4 @ 先从sp取出上一个fp置为fp，再更新sp为sp+4
[6] bx return_temp @ 返回


+----+
+ a5 + <- sp [0] <- sp [5]
+----+
+ fp + <- sp [1] <- sp [4]
+----+
+ t1 +
+----+
+ .. +
+----+
+ tm +
+----+
+    + padding
+----+
+ an +
+----+
+ .. +
+----+
+ a5 + <- sp [call]
+----+


t1 ... tm 是需要放入存储器的局部变量
a1 ... an 是所调用函数中，参数最多的数量


因此栈帧的内容是
----------
static-link (fp)
----------
local-variables
----------
others?
----------
argn
...
argp
----------
```

# ARM指令

ARM体系结构中常见的一些算术、逻辑、移动、比较分支和存储器相关的指令如下。

**算术指令（Arithmetic instructions）：**
- `add` - 加法指令：将两个操作数相加并将结果存储在目标寄存器中。
- `sub` - 减法指令：从第一个操作数中减去第二个操作数并将结果存储在目标寄存器中。
- `rsb` - 反向减法指令：将第二个操作数减去第一个操作数并将结果存储在目标寄存器中。
- `neg` - 取反指令：将操作数取反并将结果存储在目标寄存器中。
- `mul` - 乘法指令：将两个操作数相乘并将结果存储在目标寄存器中。
- `sdiv` - 除法指令：将两个操作数相除并将结果存储在目标寄存器中。

**逻辑指令（Logical instructions）（用不到）：**
- `and` - 与指令：对两个操作数执行逻辑与运算并将结果存储在目标寄存器中。
- `orr` - 或指令：对两个操作数执行逻辑或运算并将结果存储在目标寄存器中。

**移动指令（Move）：**
- `mov` - 移动指令：将源寄存器的内容复制到目标寄存器中。

**比较和分支指令（Compare and branch）：**
- `cmp` - 比较指令：比较两个操作数的值，并设置相应的条件码。
- `beq` - 如果等于则分支指令：如果前一个比较的结果为相等，则跳转到指定的标签或地址。
- `bne` - 如果不等于则分支指令：如果前一个比较的结果为不相等，则跳转到指定的标签或地址。
- `bge` - 如果大于或等于则分支指令：如果前一个比较的结果为大于或等于，则跳转到指定的标签或地址。
- `bgt` - 如果大于则分支指令：如果前一个比较的结果为大于，则跳转到指定的标签或地址。
- `ble` - 如果小于或等于则分支指令：如果前一个比较的结果为小于或等于，则跳转到指定的标签或地址。
- `blt` - 如果小于则分支指令：如果前一个比较的结果为小于，则跳转到指定的标签或地址。
- `b` - 无条件分支指令：无条件地跳转到指定的标签或地址。
- `bx` - 分支和交换指令：跳转到目标地址，并根据目标地址的最低位切换执行状态。
- `bl` - 分支链接指令：跳转到目标地址，并将返回地址存储在链接寄存器中。
- `blx` - 分支链接和交换指令：跳转到目标地址，并根据目标地址的最低位切换执行状态，并将返回地址存储在链接寄存器中。

**存储器指令（Memory instructions）：**
- `ldr` - 加载指令：从内存中加载数据到目标寄存器中。
  - ldr rd, =f是一个伪指令，用于将标号f的地址加载到寄存器rd中。该指令会在编译时被汇编器转换为合适的加载指令序列。
- `str` - 存储指令：将源寄存器中的数据存储到内存中。

**表**

| Instruction                          | Meaning                                        |
| ------------------------------------ | ---------------------------------------------- |
| add destReg, srcReg, op2             | destReg = srcReg + op2                         |
| sub destReg, srcReg, op2             | destReg = srcReg - op2                         |
| rsb destReg, srcReg, op2             | destReg = op2 - srcReg                         |
| mul destReg, srcReg1, srcReg2        | destReg = srcReg1 * srcReg2                    |
| and destReg, srcReg, op2             | destReg = srcReg AND op2                       |
| orr destReg, srcReg, op2             | destReg = srcReg OR op2                        |
| mov destReg, op2                     | destReg = op2                                  |
| ldr destReg, [locationReg[, offset]] | destReg = content in mem location              |
| ldr destReg, =label                  | destReg = address of the label                 |
| str srcReg, [locationReg[, offset]]  | Mem location = srcReg                          |
| cmp Reg1, op2                        | perform reg1-op2 and put result status in CPSR |
| b label                              | simple branch                                  |
| bl label                             | branch with next address stored in lr register |
| bx register                          | branch to the location in the register         |
| blx register                         | same as bx but with next address stored in lr  |
| nop                                  | No operation (useful)                          |
