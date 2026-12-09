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
          A_NewObjExp(A_Pos(4,9), String("c2"))
        ),
        A_StmList(
          A_Return(A_Pos(5,5),
            A_CallExp(A_Pos(5,1),
              A_IdExp(A_Pos(5,12), String("c")), String("m"), NULL
            )
          ),
          NULL
        )
      )
    ), // end of main class
    A_ClassDeclList( // begin of A_ClassDeclList
      A_ClassDecl(A_Pos(8,1),
        String("c1"),
        NULL,
        NULL, // end of A_VarDeclList
        A_MethodDeclList( // begin of A_MethodDeclList
          A_MethodDecl(A_Pos(9,5), // begin of MethodDecl for m
            A_Type(A_Pos(9,12), A_intType, NULL),
            String("m"),
            NULL
,
            NULL, // end of A_VarDeclList
            A_StmList(
              A_Return(A_Pos(10,9),
                A_NumConst(A_Pos(10,16), 200)
              ),
              NULL
            )
          ), // end of MethodDecl for m
          NULL
        ) // end of A_MethodDeclList
      ), // end of ClassDecl for c1 
      A_ClassDeclList(
        A_ClassDecl(A_Pos(14,1),
          String("c2"),
          String("c1"),
          NULL, // end of A_VarDeclList
          A_MethodDeclList( // begin of A_MethodDeclList
            A_MethodDecl(A_Pos(15,5), // begin of MethodDecl for m
              A_Type(A_Pos(15,12), A_intType, NULL),
              String("m"),
              NULL
,
              NULL, // end of A_VarDeclList
              A_StmList(
                A_Return(A_Pos(16,9),
                  A_NumConst(A_Pos(16,16), 300)
                ),
                NULL
              )
            ), // end of MethodDecl for m
            A_MethodDeclList(
              A_MethodDecl(A_Pos(19,5), // begin of MethodDecl for m2
                A_Type(A_Pos(19,12), A_intType, NULL),
                String("m2"),
                NULL
,
                NULL, // end of A_VarDeclList
                A_StmList(
                  A_Return(A_Pos(20,9),
                    A_NumConst(A_Pos(20,16), 400)
                  ),
                  NULL
                )
              ), // end of MethodDecl for m2
              NULL
            )
          ) // end of A_MethodDeclList
        ), // end of ClassDecl for c2 
        NULL
      )
    ) // end of A_ClassDeclList
  ); // end of Prog
}
