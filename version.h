#pragma once
#include <stdio.h>

#ifndef SHIDLE_COMMIT
#define SHIDLE_COMMIT "unknown"
#endif

#ifndef SHIDLE_BUILD_DATE
#define SHIDLE_BUILD_DATE "unknown"
#endif

#define PRINT_VERSION()                                                        \
  printf("shidle: commit(%s), built(%s)\n", SHIDLE_COMMIT, SHIDLE_BUILD_DATE)
