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
          A_OpExp(A_Pos(5,23), A_EscExp(A_Pos(5,9), 
              A_StmList(
                A_AssignStm(A_Pos(5,12),
                  A_IdExp(A_Pos(5,11), String("a")),
                  A_NumConst(A_Pos(5,13), 10)
                ),
                NULL
              ),
              A_BoolConst(A_Pos(5,18), TRUE)
            ), A_or, A_EscExp(A_Pos(5,25), 
              A_StmList(
                A_AssignStm(A_Pos(5,28),
                  A_IdExp(A_Pos(5,27), String("a")),
                  A_NumConst(A_Pos(5,29), 20)
                ),
                NULL
              ),
              A_BoolConst(A_Pos(5,34), FALSE)
            ))
        ),
        A_StmList(
          A_AssignStm(A_Pos(6,7),
            A_IdExp(A_Pos(6,5), String("b")),
            A_OpExp(A_Pos(6,24), A_EscExp(A_Pos(6,9), 
                A_StmList(
                  A_AssignStm(A_Pos(6,12),
                    A_IdExp(A_Pos(6,11), String("a")),
                    A_NumConst(A_Pos(6,13), 10)
                  ),
                  NULL
                ),
                A_BoolConst(A_Pos(6,18), FALSE)
              ), A_and, A_EscExp(A_Pos(6,26), 
                A_StmList(
                  A_AssignStm(A_Pos(6,29),
                    A_IdExp(A_Pos(6,28), String("a")),
                    A_NumConst(A_Pos(6,30), 20)
                  ),
                  NULL
                ),
                A_BoolConst(A_Pos(6,35), FALSE)
              ))
          ),
          NULL
        )
      )
    ), // end of main class
    NULL // end of A_ClassDeclList
  ); // end of Prog
}
