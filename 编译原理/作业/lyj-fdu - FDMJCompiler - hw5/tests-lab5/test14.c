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
          NULL
        ), // end of VarDecl for a 
        A_VarDeclList(
          A_VarDecl(A_Pos(4,5),
            A_Type(A_Pos(4,5), A_intArrType, NULL),
            String("b"),
            NULL
          ), // end of VarDecl for b 
          NULL
        )
      ), // end of A_VarDeclList
      A_StmList(
        A_AssignStm(A_Pos(5,6),
          A_IdExp(A_Pos(5,5), String("a")),
          A_NewIntArrExp(A_Pos(5,7), A_NumConst(A_Pos(5,15), 10))
        ),
        A_StmList(
          A_AssignStm(A_Pos(6,6),
            A_IdExp(A_Pos(6,5), String("b")),
            A_NewIntArrExp(A_Pos(6,7), A_NumConst(A_Pos(6,15), 20))
          ),
          A_StmList(
            A_AssignStm(A_Pos(7,9),
              A_ArrayExp(A_Pos(6,1), A_IdExp(A_Pos(7,5), String("b")), A_NumConst(A_Pos(7,7), 2)),
              A_IdExp(A_Pos(7,10), String("a"))
            ),
            NULL
          )
        )
      )
    ), // end of main class
    NULL // end of A_ClassDeclList
  ); // end of Prog
}
