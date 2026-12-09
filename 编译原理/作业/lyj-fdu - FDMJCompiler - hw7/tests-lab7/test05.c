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
        A_VarDeclList(
          A_VarDecl(A_Pos(4,5),
            A_Type(A_Pos(4,5), A_intType, NULL),
            String("b"),
            NULL
          ), // end of VarDecl for b 
          NULL
        )
      ), // end of A_VarDeclList
      A_StmList(
        A_AssignStm(A_Pos(5,7),
          A_IdExp(A_Pos(5,5), String("b")),
          A_OpExp(A_Pos(5,17), A_OpExp(A_Pos(5,12), A_IdExp(A_Pos(5,10), String("a")), A_plus, A_NumConst(A_Pos(5,14), 1)), A_minus, A_OpExp(A_Pos(5,26), A_OpExp(A_Pos(5,22), A_IdExp(A_Pos(5,20), String("a")), A_times, A_IdExp(A_Pos(5,24), String("a"))), A_div, A_IdExp(A_Pos(5,28), String("a"))))
        ),
        NULL
      )
    ), // end of main class
    NULL // end of A_ClassDeclList
  ); // end of Prog
}
