/*Epoch #1 (GB - Yuji Akagiri)*/
#include <stdio.h>
#include <string.h>
#include <direct.h>
#include <stdlib.h>
#include <stddef.h>

/*Dragon Slayer I*/
#define EPOCH1_VER_DS		0
/*Doraemon*/
#define EPOCH1_VER_DOR		1

enum Epoch1EventTypes
{
	EPOCH1_EVENT_UNKNOWN0 = 0,
	EPOCH1_EVENT_REPEAT_START,
	EPOCH1_EVENT_REPEAT_END,
	EPOCH1_EVENT_REPEAT_ALT_END,
	EPOCH1_EVENT_PROG_CHANGE,
	EPOCH1_EVENT_RESTART,
	EPOCH1_EVENT_STOP,
	EPOCH1_EVENT_NR51,
};

unsigned int EPOCH1_STATUS_NOTE_MIN;
unsigned int EPOCH1_STATUS_NOTE_MAX;
unsigned int EPOCH1_STATUS_NOTE;
unsigned int EPOCH1_STATUS_REST;
unsigned int EPOCH1_STATUS_TIE;

unsigned int EventMap[256];

/*Function prototypes*/
void Epoch1Proc(int bank, char parameters[4][100]);