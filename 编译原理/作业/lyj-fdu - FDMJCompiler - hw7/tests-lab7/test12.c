#include <stdlib.h>
#include "../fdmjast.h"
#include "../prog1.h"
A_prog prog1() {
return
  A_Prog(A_Pos(2,1),
    A_MainMethod(A_Pos(2,1), // begin of main class
      A_VarDeclList( // begin of A_VarDeclList
        A_VarDecl(A_Pos(3,5),
          A_Type(A_Pos(3,5), A_intType, NULL),
          String("a"),
          A_ExpList(
            A_NumConst(A_Pos(3,5), 10),
            NULL
          )
        ), // end of VarDecl for a 
        NULL
      ), // end of A_VarDeclList
      A_StmList(
        A_IfStm(A_Pos(4,5),
          A_OpExp(A_Pos(4,11), A_IdExp(A_Pos(4,9), String("a")), A_less, A_NumConst(A_Pos(4,13), 20)),
          A_AssignStm(A_Pos(5,11),
            A_IdExp(A_Pos(5,9), String("a")),
            A_OpExp(A_Pos(5,15), A_IdExp(A_Pos(5,13), String("a")), A_plus, A_NumConst(A_Pos(5,17), 1))
          ),
          A_NestedStm(A_Pos(6,10),
            A_StmList(
              A_Putint(A_Pos(7,9),
                A_IdExp(A_Pos(7,16), String("a"))),
              A_StmList(
                A_AssignStm(A_Pos(8,11),
                  A_IdExp(A_Pos(8,9), String("a")),
                  A_NumConst(A_Pos(8,13), 20)
                ),
                NULL
              )
            )
          )
        ),
        NULL
      )
    ), // end of main class
    NULL // end of A_ClassDeclList
  ); // end of Prog
}
