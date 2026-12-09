#include <stdlib.h>
#include "../fdmjast.h"
#include "../prog1.h"
A_prog prog1() {
return
  A_Prog(A_Pos(2,1),
    A_MainMethod(A_Pos(2,1), // begin of main class
      A_VarDeclList( // begin of A_VarDeclList
        A_VarDecl(A_Pos(3,5),
          A_Type(A_Pos(3,5), A_intArrType, NULL),
          String("a"),
          A_ExpList(
            A_NumConst(A_Pos(3,5), 1),
            A_ExpList(
              A_NumConst(A_Pos(3,5), 2),
              A_ExpList(
                A_NumConst(A_Pos(3,5), 3),
                NULL
              )
            )
          )
        ), // end of VarDecl for a 
        NULL
      ), // end of A_VarDeclList
      A_StmList(
        A_AssignStm(A_Pos(4,10),
          A_ArrayExp(A_Pos(3,1), A_IdExp(A_Pos(4,5), String("a")), A_NumConst(A_Pos(4,7), 1)),
          A_ArrayExp(A_Pos(4,1), A_IdExp(A_Pos(4,12), String("a")), A_NumConst(A_Pos(4,14), 2))
        ),
        A_StmList(
          A_Return(A_Pos(5,5),
            A_ArrayExp(A_Pos(5,1), A_IdExp(A_Pos(5,12), String("a")), A_NumConst(A_Pos(5,14), 1))
          ),
          NULL
        )
      )
    ), // end of main class
    NULL // end of A_ClassDeclList
  ); // end of Prog
}
