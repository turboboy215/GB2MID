/*Epoch #2 (GBC - Takahusa Hirano)*/
#include <stdio.h>
#include <string.h>
#include <direct.h>
#include <stdlib.h>
#include <stddef.h>

#define EPOCH2_VER_STD			1

enum Epoch2EventTypes
{
	EPOCH2_EVENT_UNKNOWN0 = 0,
	EPOCH2_EVENT_REST,
	EPOCH2_EVENT_PROG_CHANGE,
	EPOCH2_EVENT_PAN,
	EPOCH2_EVENT_PITCH_MOD,
	EPOCH2_EVENT_MARKER,
};

unsigned int EPOCH2_STATUS_NOTE_MIN;
unsigned int EPOCH2_STATUS_NOTE_MAX;

unsigned int EventMap[256];

/*Function prototypes*/
void Epoch2Proc(int bank);