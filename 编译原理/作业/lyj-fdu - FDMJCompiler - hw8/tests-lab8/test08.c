#include <stdlib.h>
#include "../fdmjast.h"
#include "../prog1.h"
A_prog prog1() {
return
  A_Prog(A_Pos(2,1),
    A_MainMethod(A_Pos(2,1), // begin of main class
      NULL, // end of A_VarDeclList
      NULL

    ), // end of main class
    A_ClassDeclList( // begin of A_ClassDeclList
      A_ClassDecl(A_Pos(5,1),
        String("c1"),
        NULL,
        NULL, // end of A_VarDeclList
        A_MethodDeclList( // begin of A_MethodDeclList
          A_MethodDecl(A_Pos(6,5), // begin of MethodDecl for m1
            A_Type(A_Pos(6,12), A_intArrType, NULL),
            String("m1"),
            NULL
,
            A_VarDeclList( // begin of A_VarDeclList
              A_VarDecl(A_Pos(7,9),
                A_Type(A_Pos(7,9), A_intArrType, NULL),
                String("a"),
                A_ExpList(
                  A_NumConst(A_Pos(7,9), 1),
                  NULL
                )
              ), // end of VarDecl for a 
              NULL
            ), // end of A_VarDeclList
            A_StmList(
              A_Return(A_Pos(8,9),
                A_IdExp(A_Pos(8,16), String("a"))
              ),
              NULL
            )
          ), // end of MethodDecl for m1
          NULL
        ) // end of A_MethodDeclList
      ), // end of ClassDecl for c1 
      NULL
    ) // end of A_ClassDeclList
  ); // end of Prog
}
