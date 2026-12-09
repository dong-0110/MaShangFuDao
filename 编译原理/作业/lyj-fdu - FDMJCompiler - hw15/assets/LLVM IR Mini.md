# LLVM IR Mini

[TOC]

# Convention

选择32还是64与机器有关，我们就翻译成i64（但是树莓派是32位需要改）

# Notation

- `T` stands for i64 or i64* (i64* can also be ptr, which is opaque pointer)
  - opaque pointer是新特性，能够自动推断类型。但既然我们只有64位，建议直接写i64*。
- `BOP` stands for one of the binary operations: add, sub, mul, and sdiv
- `CND` stands for one of the comparison conditions: eq, ne, sgt (s stands for "signed"), sge, slt, and sle
- `OP` can be a constant or a local, or when its a ptr type, some pointer manipulation of LLVM IR can be done. 
- `%L` stands for any local. 

# Instruction

| Instruction                                         | Meaning                                                      |
| --------------------------------------------------- | ------------------------------------------------------------ |
| %L = BOP i64 OP1, OP2                               | perform BOP on OP1 and OP2 and store into %L                 |
| %L = inttoptr i64 OP to i64*                        | convert an integer OP to a ptr and return to %L              |
| %L = ptrtoint i64* OP to i64                        | convert a ptr OP to an integer and return to %L              |
| %L = load T, i64* OP                                | load the value at the location OP, with return type T        |
| store T OP1, i64* OP2                               | store value OP1 into the location OP2                        |
| %L = icmp CND i64 OP1, OP2                          | compare two numbers and return the one-bit result to %L      |
| br i1 \<cond\>, label \<iftrue\>, label \<iffalse\> | Conditional branch, where \<cond\> is a one-bit value        |
| br label \<dest\>                                   | Unconditional branch                                         |
| %L = call T1 OP1(T2 OP2, ..., Tn OPN)               | call the function and return a value                         |
| call void OP1(T2 OP2, ... ,Tn OPN)                  | call the function                                            |
| ret T OP                                            | function return value                                        |
| ret void                                            | function return                                              |
| %L = alloca T, align 8                              | allocate stack space for T (64 bit, so align 8 bytes), and returns the address to %L |
| %L = phi i64 [ \<val0\>, \<label0\>], ...           | The phi function                                             |
| %L = getelementptr i64* OP1, i64 OP2                | Add offset OP2 to ptr OP1 and returns a new ptr to %L. Use i64 instead of i64 for 64bit architectures. |
| %L = sext T1 OP1 to T2                              | convert integers among i1, i64, and i64                      |

- getelementptr与Tiger IR不匹配，暂时用不到，指针偏移都是BOP+inttoptr



