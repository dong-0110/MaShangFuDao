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
        A_WhileStm(A_Pos(4,5),
          A_OpExp(A_Pos(4,14), A_IdExp(A_Pos(4,12), String("a")), A_le, A_NumConst(A_Pos(4,17), 20)),
          A_AssignStm(A_Pos(5,11),
            A_IdExp(A_Pos(5,9), String("a")),
            A_OpExp(A_Pos(5,15), A_IdExp(A_Pos(5,13), String("a")), A_plus, A_NumConst(A_Pos(5,17), 1))
          )
        ),
        NULL
      )
    ), // end of main class
    NULL // end of A_ClassDeclList
  ); // end of Prog
}
