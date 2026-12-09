# FDMJ

[TOC]

# Syntax

```java
Prog -> MainMethod ClassDeclList
	MainMethod -> public int main '(' ')' '{' VarDeclList StmList '}'
  	VarDeclList -> ε | VarDecl VarDeclList
  		VarDecl -> class id id ';' 
        				| int id ';' ｜ int id '=' IntConst ';' 
        				| int '[' ']' id ';' | int '[' ']' id '=' '{' IntConstList '}' ';'
			IntConst -> NUM | '-' NUM
			IntConstList -> ε | IntConst IntConstRest
				IntConstRest -> ε | ',' IntConst IntConstRest
		StmList -> ε | Stm StmList
			Stm -> '{' StmList '}' 
						| if '(' Exp ')' Stm else Stm | if '(' Exp ')' Stm 
						| while '(' Exp ')' Stm | while '(' Exp ')' ';'
						| Exp '=' Exp ';' 
						| Exp '[' ']' '=' '{' ExpList '}' ';' 
						| Exp '.' id '(' ExpList ')' ';' 
						| continue ';' | break ';' 
						| return Exp ';' 
						| putint '(' Exp ')' ';' | putch '(' Exp ')' ';' 
						| putarray '(' Exp ',' Exp ')' ';' 
						| starttime '(' ')' ';' | stoptime '(' ')' ';'
			Exp -> NUM | true | false | length '(' Exp ')'
						| getint '(' ')' | getch '(' ')' | getarray '(' Exp ')'
						| id
						| this
						| new int '[' Exp ']' | new id '(' ')'
						| Exp op Exp | '!' Exp | '-' Exp // op stands for "+, - , * , / , || , && , < , <= , > , >= , == , != "
						| '(' Exp ')' | '(' '{' StmList '}' Exp ')'
						| Exp '.' id
						| Exp '.' id '(' ExpList ')'
						| Exp '[' Exp ']'
				ExpList -> ε | Exp ExpRest
					ExpRest -> ε | ',' Exp ExpRest
	ClassDeclList -> ε | ClassDecl ClassDeclList
  	ClassDecl -> public class id '{' VarDeclList MethodDeclList '}' 
  					| public class id extends id '{' VarDeclList MethodDeclList '}'
			MethodDeclList -> ε | MethodDecl MethodDeclList
				MethodDecl -> public Type id '(' FormalList ')' '{' VarDeclList StmList '}'
					Type -> class id | int | int '[' ']'
					FormalList -> ε | Type id FormalRest
						FormalRest -> ε | ',' Type id FormalRest
```

## Overall Structure

```java
public int main() {
  // vars
  // stms
}

public class A {
  // vars
  // methods
}

// classes
```
- Variable Declarations
  - local variable: defined in a method (including the main method)
  - class variable: defined in a class, which only “exists” with a class instance (object). A class variable `b` of class `A` can only be accessed using `this.b` inside class, using `A.b` outside class.
  - There are **no** “global” variables.
  - All arrays are in the heap memory.
- Class Inheritance
  - “extends” means subclass. 
  - A subclass inherits the class variables and methods from all its ancestor classes. 
  - However, if a variable in the subclass have the same name as its parent/ancestor, then the variable is “redefined” in the subclass.

## Comments

- `//...` in 1 line
- `/*...*/` in n line(s)
- Comments are not treated as part of the program

# Type Checking

## Types

### Data Type (3)

> FDMJ is strongly typed and static typed！ 

1. integer type
2. array type (of integers)
3. class type (also called an object type, with a class name)
   - Java class variables
     - Class-wide variables
       - Using static keyword (e.g. class c {static int a;…})
       - We don’t have these in FDMJ
     - Object (instance) variables
       - Act more like a record (e.g. class c {int a;})
       - What we have in FDMJ are public object variables
   - Java methods are also of class level or object level (static method; Non-static method)
     - We only have non-static public methods in FDMJ
   - Inheritance
     - Java
       - A sub-class inherits the variables and the methods of the (super) class. This inheritance relationship is transitive.
       - Can override (public) variables and methods
         - variables: overridden by same name. 
         - methods: overridden by the same name and signature (polymorphism)
     - FDMJ
       - 子类继承父类的变量，但不能重复声明同名变量
       - 子类继承父类的方法，可以重写方法的实现，但方法的签名(返回值和参数列表)不能改变
       - 只能单继承，不允许multiple；不允许成环

### Value Type (4)

> In FDMJ “everything represents a value”, useful in type checking 

1. integer value (abbreviated as “value”)
   - 只有整型的变量或常量才有value（FDMJ都是int32）
   - 变量如：int a;
   - 常量如：1
2. pointer value (abbreviated as “pointer”)
   - 只有数组或类的对象或匿名对象才有pointer
   - 对象如：int[] a;（数组对象），class C;（类对象）
   - 匿名对象如：{1, 2, 3}（匿名数组对象），new C()（匿名类对象）
3. location value (of all data types, abbreviated as “location”)
   - For a memory location (either in the stack or in heap space). 
   - Each location is dedicated for a specific data type and holds 32 bits (for this class).
   - 只有左值（变量或对象）有location，右值（常量或匿名对象）没有location
   - 但注意匿名对象中的变量是左值（如new C().obj = 2;，虽然这样做没有意义，但是是合法的）
4. method value
   - Representing function entrance location (instruction space)
   - Note we don’t have goto statements in FDMJ.

### Name Type (3)

>  FDMJ uses name equivalence 

1. variable name: 
   - Associated with 1 of the three data types
   - Carries 2 values: a location value and an integer/pointer value (if defined)
   - A variable name stands for either: (e.g. variable name is a)
     - an integer type has location value and integer value (e.g. int a;)
     - an array type has location value and pointer value (e.g. int[] a;)
     - a class type has location value and pointer value (e.g. class A a;)
   - A variable is only in the scope where it is declared
     - In a method, or （包括传入的，和声明的；FDMJ传值(integer/pointer)，不传引用(location)）
     - In a class
2. class name
   - Is an alias for class type
   - Is not associated with any value
   - A class name is used for defining either: (e.g. class name is A)
     - a variable of a class type (e.g. “class A o;”)
     - an anonymous variable which only has pointer value (e.g. “new A()”)
3. method name:
   - Is a pointer value, which is the “address” of a “function” (or a method). No location value is associated. 
   - The exact “address” of a method 
     - depends on the object on which it is called (also based on the inheritance hierarchy). 
     - Or it’s determined at link time (if it’s an external function).

### Casting

> FDMJ doesn’t have casting, but we allow upcasting

- Basically because we only have integer (32 bits to be specific)
- But we do allow upcasting (inheritance)!
  - upcasting相当于丢掉子类的一些性质变成父类
  - 比如，允许类赋值操作：Father o = new Son();
  - o的location和value都是Father（比如float f = i; 整型放到了float的location和value里了）
  - 因此，此后o只能调用父类中存在的变量和方法；但如果调用了子类重写的方法，则调用子类的实现
  - 在typechecking里，我们不管它调用什么函数，只检查右边是否是左边的类型或左边的孩子
  - 那我们怎么o.m()知道调用是父类还是子类的方法实现呢？在赋值时，entry会记录method到底指向父类还是子类的method实现。这是runtime做的事情（dynamic method）

## Rules

```java
Prog -> MainMethod ClassDeclList
	MainMethod -> public int main '(' ')' '{' VarDeclList StmList '}'
  	VarDeclList -> ε | VarDecl VarDeclList
  		VarDecl -> class id id ';' // position + pointer of class; check 1st id (class name)
        				| int id ';' ｜ int id '=' IntConst ';' // position + integer
        				| int '[' ']' id ';' | int '[' ']' id '=' '{' IntConstList '}' ';' // position + pointer of array
			IntConst -> NUM | '-' NUM
			IntConstList -> ε | IntConst IntConstRest
				IntConstRest -> ε | ',' IntConst IntConstRest
		StmList -> ε | Stm StmList
			Stm -> '{' StmList '}' 
						| if '(' Exp ')' Stm else Stm | if '(' Exp ')' Stm // check Exp (at least integer)
						| while '(' Exp ')' Stm | while '(' Exp ')' ';' // same above
						| Exp '=' Exp ';' // check 2nd Exp (at least integer/pointer) and 1st Exp (location + value of 2nd Exp or upcasting)
						| Exp '[' ']' '=' '{' ExpList '}' ';' // check ExpList (all Exp at least integer) and 1st Exp (location + pointer of array)
						| Exp '.' id '(' ExpList ')' ';' // check Exp (pointer of class), id (method within Exp or its father) and ExpList (correspond to fomalList of id)
						| continue ';' | break ';' // check nothing
						| return Exp ';' // check Exp (value(s) of return of method)
						| putint '(' Exp ')' ';' | putch '(' Exp ')' ';' // check Exp (at least integer)
						| putarray '(' Exp ',' Exp ')' ';' // check 1st Exp (at least integer) and 2nd Exp (at least pointer of array)
						| starttime '(' ')' ';' | stoptime '(' ')' ';' // check nothing
			Exp -> NUM | true | false | length '(' Exp ')' // integer; check Exp (at least pointer of array)
						| getint '(' ')' | getch '(' ')' | getarray '(' Exp ')' // same above
						| id // position + integer/pointer; check id (variable name)
						| this // pointer; check scope (must be used inside class name)
						| new int '[' Exp ']' | new id '(' ')' // pointer (anonymous variable); check Exp (at least integer)
						| Exp op Exp | '!' Exp | '-' Exp // integer; check Exp (integer)
						| '(' Exp ')' | '(' '{' StmList '}' Exp ')' // value(s) of Exp
						| Exp '.' id // position + value of id; check Exp (at least pointer of class) and id (variable name inside Exp)
						| Exp '.' id '(' ExpList ')' // value(s) of return of id; check Exp (at least pointer of class), id (method name inside Exp or its father) and ExpList (correspond to fomalList of id)
						| Exp '[' Exp ']' // position + integer; check 1st Exp (at least pointer of array) and 2nd Exp (at least integer)
				ExpList -> ε | Exp ExpRest
					ExpRest -> ε | ',' Exp ExpRest
	ClassDeclList -> ε | ClassDecl ClassDeclList
  	ClassDecl -> public class id '{' VarDeclList MethodDeclList '}' 
  					| public class id extends id '{' VarDeclList MethodDeclList '}' // check "extends id" acyclic
			MethodDeclList -> ε | MethodDecl MethodDeclList
				MethodDecl -> public Type id '(' FormalList ')' '{' VarDeclList StmList '}'
					Type -> class id | int | int '[' ']'
					FormalList -> ε | Type id FormalRest
						FormalRest -> ε | ',' Type id FormalRest
```

## Checking

1. 初始阶段：初始化静态全局变量（静态是为了仅在本文件中使用，全局是为了函数少传些参数）
   1. cenv：类环境（class environment）
      - class_id →  E_classEntry
      - E_classEntry中包括
        - vtbl：类变量环境（variable environment）
          - var_id →  E_varEntry
        - mtbl：类方法环境（method environment）
          - meth_id →  E_methodEntry
   2. venv：变量环境（variable environment）
      - var_id →  E_varEntry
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
   3. 检查方法时会遇到变量声明、stm和exp，需要特别注意
      - 每次进入一个方法S_beginScope(venv)，检查退出后S_endScope(venv)
      - 类变量、方法变量（包括方法的参数），都不能重定义
      - 检查类型为class的变量时，需要查询cenv看这个class是否存在
      - 赋值给类型为class的变量时，需要检查是否为其本身或其子类

# Translate

## Strategy

一边做类型检查一边翻译

- 类型检查在transXXX的函数体（semant）
- 翻译在transXXX的return部分，通过调用专用的翻译函数实现（translate）

## Data Structure

- 按照虎书上的描述，设计Tr_exp，用以将semant和translate模块解耦合（translate）
  - Ex代表有返回值的exp，包装了T_exp
  - Nx代表无返回值的stm，包装了T_stm
  - Cx代表条件语句，包装了T_stm，以及真假label的两个patchList
- 用Tr_Ex, Tr_Nx, Tr_Cx将T_exp, T_stm, Cx包装为Tr_exp（translate）
- 用unEx, unNx, unCx将Tr_exp转换为T_exp, T_stm, Cx，即实现3类Tr_exp的相互转换（translate）
  - unEx
    - Tr_ex直接返回其中的T_exp
    - Tr_nx用T_Escq返回0，这是自定义的返回值，没有实际意义
    - Tr_cx会填充patchList，并利用T_Escq根据真假label返回1或0
  - unNx
    - Ex用T_Exp包装其中的T_exp返回
    - Tr_nx直接返回其中的T_stm
    - Tr_cx会填充patchList，并根据真假label将一个临时变量赋值为1或0，没有实际意义
  - unCx
    - Tr_ex用T_Cjump根据其中的T_exp是否等于0占位真假patchList返回Cx
    - Tr_nx无法包装为Cx，会报错
    - Tr_cx直接返回其中的Cx

## Translate without array and class

- 本次翻译不考虑array和class，关键在于运算、赋值、条件三部分（translate）
- 运算
  - 算术运算（+, -, ...）：包装成T_Binop，返回Tr_Ex
  - 比较运算（>, <, ...）：包装成T_Cjump，其中真假label的patchList待填充，返回Tr_Cx
  - or：填充第一个Exp的false label为next，将两个Exp的true label给join起来待填充，第二个Exp的false label也待填充，返回Tr_Cx
  - and：填充第一个Exp的true label为next，将两个Exp的false label给join起来待填充，第二个Exp的true label也待填充，返回Tr_Cx
  - 取反运算：使用unCx获得一个Cx，交换其真假label的patchList，返回Tr_Cx
- 赋值：
  - 使用unEx获得一个T_exp然后赋值
- 条件
  - if
    - 使用unCx获得一个Cx，然后对patchList进行填充，据是否有else返回不同的语句
  - while
    - 使用unCx获得一个Cx，然后对patchList进行填充，据是否有loop返回不同的语句
    - 在semant模块中会维护whiletests和whileends两个标签栈，以检查continue和break是否在while中

