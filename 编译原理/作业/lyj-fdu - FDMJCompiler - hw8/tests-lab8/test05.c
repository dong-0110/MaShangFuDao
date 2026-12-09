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
        NULL
      ), // end of A_VarDeclList
      A_StmList(
        A_AssignStm(A_Pos(4,7),
          A_IdExp(A_Pos(4,5), String("a")),
          A_NewIntArrExp(A_Pos(4,9), A_NumConst(A_Pos(4,17), 4))
        ),
        A_StmList(
          A_ArrayInit(A_Pos(5,9),
            A_IdExp(A_Pos(5,5), String("a")),
            A_ExpList(
              A_NumConst(A_Pos(5,12), 1),
              A_ExpList(
                A_NumConst(A_Pos(5,15), 2),
                A_ExpList(
                  A_NumConst(A_Pos(5,18), 3),
                  A_ExpList(
                    A_NumConst(A_Pos(5,21), 4),
                    NULL
                  )
                )
              )
            )
          ),
          NULL
        )
      )
    ), // end of main class
    NULL // end of A_ClassDeclList
  ); // end of Prog
}
