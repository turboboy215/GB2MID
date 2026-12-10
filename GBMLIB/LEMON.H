/*Lemon Player*/
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stddef.h>

#define LEMON_VER_STD			1
#define LEMON_VER_4INST			2

unsigned int LEMON_STATUS_NONE;
unsigned int LEMON_STATUS_VOL;
unsigned int LEMON_STATUS_PAN;
unsigned int LEMON_STATUS_NOP;

/*Function prototypes*/
void LemonProc(char parameters[4][100]);