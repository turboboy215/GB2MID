/*Codemasters? (Micro Machines 1/2)*/
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stddef.h>

#define MICRO_VER_MM1			1
#define MICRO_VER_MM2			2

enum MicroEventTypes
{
	MICRO_EVENT_UNKNOWN1 = 0,
	MICRO_EVENT_NOP1,
	MICRO_EVENT_PROG_CHANGE,
	MICRO_EVENT_SPEED,
	MICRO_EVENT_VOL,
	MICRO_EVENT_BREAK,
	MICRO_EVENT_JUMP,
	MICRO_EVENT_SLIDE_UP,
	MICRO_EVENT_SLIDE_DOWN,
};

unsigned int MICRO_STATUS_NO_NOTE;
unsigned int MICRO_STATUS_NOTE_MIN;
unsigned int MICRO_STATUS_NOTE_MAX;
unsigned int MICRO_PATTERN_STATUS_STOP;
unsigned int MICRO_PATTERN_STATUS_RESTART;
unsigned int EventMap[256];

/*Function prototypes*/
void MicroProc(int bank);