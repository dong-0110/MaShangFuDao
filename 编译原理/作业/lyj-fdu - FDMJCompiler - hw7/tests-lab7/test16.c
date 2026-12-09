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
            A_ExpList(
              A_NumConst(A_Pos(4,5), 20),
              NULL
            )
          ), // end of VarDecl for b 
          NULL
        )
      ), // end of A_VarDeclList
      A_StmList(
        A_IfStm(A_Pos(5,5),
          A_OpExp(A_Pos(5,25), A_OpExp(A_Pos(5,16), A_OpExp(A_Pos(5,11), A_IdExp(A_Pos(5,9), String("a")), A_greater, A_NumConst(A_Pos(5,13), 10)), A_or, A_OpExp(A_Pos(5,21), A_IdExp(A_Pos(5,19), String("a")), A_less, A_IdExp(A_Pos(5,23), String("b")))), A_or, A_BoolConst(A_Pos(5,28), FALSE)),
          A_AssignStm(A_Pos(6,11),
            A_IdExp(A_Pos(6,9), String("a")),
            A_IdExp(A_Pos(6,13), String("b"))
          ),
          A_IfStm(A_Pos(8,9),
            A_OpExp(A_Pos(8,38), A_OpExp(A_Pos(8,19), A_OpExp(A_Pos(8,15), A_IdExp(A_Pos(8,13), String("a")), A_greater, A_NumConst(A_Pos(8,17), 5)), A_and, A_EscExp(A_Pos(8,22), 
                  A_StmList(
                    A_AssignStm(A_Pos(8,25),
                      A_IdExp(A_Pos(8,24), String("a")),
                      A_NumConst(A_Pos(8,26), 10)
                    ),
                    NULL
                  ),
                  A_OpExp(A_Pos(8,32), A_IdExp(A_Pos(8,30), String("a")), A_less, A_NumConst(A_Pos(8,34), 20))
                )), A_and, A_BoolConst(A_Pos(8,41), TRUE)),
            A_AssignStm(A_Pos(9,15),
              A_IdExp(A_Pos(9,13), String("a")),
              A_OpExp(A_Pos(9,19), A_IdExp(A_Pos(9,17), String("b")), A_minus, A_NumConst(A_Pos(9,21), 1))
            ),
            NULL
          )
        ),
        NULL
      )
    ), // end of main class
    NULL // end of A_ClassDeclList
  ); // end of Prog
}
