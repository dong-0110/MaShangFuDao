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
              NULL
            )
          )
        ), // end of VarDecl for a 
        A_VarDeclList(
          A_VarDecl(A_Pos(4,5),
            A_Type(A_Pos(4,5), A_idType, String("c1")),
            String("c"),
            NULL
          ), // end of VarDecl for c 
          NULL
        )
      ), // end of A_VarDeclList
      A_StmList(
        A_AssignStm(A_Pos(5,7),
          A_IdExp(A_Pos(5,5), String("c")),
          A_NewObjExp(A_Pos(5,9), String("c1"))
        ),
        A_StmList(
          A_Return(A_Pos(6,5),
            A_CallExp(A_Pos(6,1),
              A_IdExp(A_Pos(6,12), String("c")), String("m"), A_ExpList(
                A_IdExp(A_Pos(6,16), String("c")),
                A_ExpList(
                  A_IdExp(A_Pos(6,19), String("a")),
                  A_ExpList(
                    A_NumConst(A_Pos(6,22), 233),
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
    A_ClassDeclList( // begin of A_ClassDeclList
      A_ClassDecl(A_Pos(9,1),
        String("c1"),
        NULL,
        A_VarDeclList( // begin of A_VarDeclList
          A_VarDecl(A_Pos(10,5),
            A_Type(A_Pos(10,5), A_intType, NULL),
            String("x"),
            NULL
          ), // end of VarDecl for x 
          NULL
        ), // end of A_VarDeclList
        A_MethodDeclList( // begin of A_MethodDeclList
          A_MethodDecl(A_Pos(11,5), // begin of MethodDecl for m
            A_Type(A_Pos(11,12), A_intType, NULL),
            String("m"),
            A_FormalList(
              A_Formal(A_Pos(11,19), A_Type(A_Pos(11,19), A_idType, String("c1")), String("f1")),
              A_FormalList(
              A_Formal(A_Pos(11,32), A_Type(A_Pos(11,32), A_intArrType, NULL), String("f2")),
              A_FormalList(
              A_Formal(A_Pos(11,42), A_Type(A_Pos(11,42), A_intType, NULL), String("f3")),
              NULL
            )
            )
            ),
            NULL, // end of A_VarDeclList
            A_StmList(
              A_Return(A_Pos(12,9),
                A_OpExp(A_Pos(12,29), A_OpExp(A_Pos(12,21), A_ClassVarExp(A_Pos(12,18), A_IdExp(A_Pos(12,16), String("f1")), String("x")), A_plus, A_ArrayExp(A_Pos(12,1), A_IdExp(A_Pos(12,23), String("f2")), A_NumConst(A_Pos(12,26), 1))), A_plus, A_IdExp(A_Pos(12,31), String("f3")))
              ),
              NULL
            )
          ), // end of MethodDecl for m
          NULL
        ) // end of A_MethodDeclList
      ), // end of ClassDecl for c1 
      NULL
    ) // end of A_ClassDeclList
  ); // end of Prog
}
