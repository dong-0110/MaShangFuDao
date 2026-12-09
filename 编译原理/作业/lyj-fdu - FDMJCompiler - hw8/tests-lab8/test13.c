#include <stdlib.h>
#include "../fdmjast.h"
#include "../prog1.h"
A_prog prog1() {
return
  A_Prog(A_Pos(2,1),
    A_MainMethod(A_Pos(2,1), // begin of main class
      A_VarDeclList( // begin of A_VarDeclList
        A_VarDecl(A_Pos(3,5),
          A_Type(A_Pos(3,5), A_idType, String("c1")),
          String("c"),
          NULL
        ), // end of VarDecl for c 
        NULL
      ), // end of A_VarDeclList
      A_StmList(
        A_AssignStm(A_Pos(4,7),
          A_IdExp(A_Pos(4,5), String("c")),
          A_NewObjExp(A_Pos(4,9), String("c1"))
        ),
        A_StmList(
          A_CallStm(A_Pos(5,7),
            A_IdExp(A_Pos(5,5), String("c")), String("m1"), NULL
          ),
          NULL
        )
      )
    ), // end of main class
    A_ClassDeclList( // begin of A_ClassDeclList
      A_ClassDecl(A_Pos(8,1),
        String("c1"),
        NULL,
        A_VarDeclList( // begin of A_VarDeclList
          A_VarDecl(A_Pos(9,5),
            A_Type(A_Pos(9,5), A_intType, NULL),
            String("x"),
            NULL
          ), // end of VarDecl for x 
          NULL
        ), // end of A_VarDeclList
        A_MethodDeclList( // begin of A_MethodDeclList
          A_MethodDecl(A_Pos(10,5), // begin of MethodDecl for m1
            A_Type(A_Pos(10,12), A_intType, NULL),
            String("m1"),
            NULL
,
            NULL, // end of A_VarDeclList
            A_StmList(
              A_Return(A_Pos(11,9),
                A_ClassVarExp(A_Pos(11,16), A_ThisExp(A_Pos(11,16)), String("x"))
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
