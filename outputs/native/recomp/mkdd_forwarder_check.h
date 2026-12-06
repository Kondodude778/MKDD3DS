#pragma once
#include <stddef.h>
#include <stdio.h>
/* Preflight only. A valid header does not prove that a 3DSX contains a working
   game. Caller owns game_file; errors identify the missing or invalid input. */
int mkdd_forwarder_check(FILE *game_file,char *error,size_t error_size);
