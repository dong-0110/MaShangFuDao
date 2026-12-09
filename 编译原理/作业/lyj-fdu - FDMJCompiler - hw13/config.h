#ifndef CONFIG_H
#define CONFIG_H

/* can only define one of envs below */

// #define LLVM_ENV
#define ARM_ENV

/* details */

#ifdef LLVM_ENV
#define ARCH_SIZE 8
#endif

#ifdef ARM_ENV
#define ARCH_SIZE 4
#endif

/* global */

#define IR_MAXLEN 200

#endif