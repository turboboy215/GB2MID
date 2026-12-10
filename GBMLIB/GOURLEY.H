/*Gerard Gourley*/
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stddef.h>

#define GOURLEY_VER_STD		1

enum GourleyEvents
{
	GOURLEY_EVENT_UNKNOWN1 = 0,
	GOURLEY_EVENT_NOP1,
	GOURLEY_EVENT_NOTE,
	GOURLEY_EVENT_DUTY,
	GOURLEY_EVENT_ENV,
	GOURLEY_EVENT_SWEEP,
	GOURLEY_EVENT_STOP,
};

unsigned int GOURLEY_STATUS_NOTE_MIN;
unsigned int GOURLEY_STATUS_NOTE_MAX;
unsigned int GOURLEY_STATUS_REST;

unsigned int EventMap[256];

/*Function prototypes*/
void GourleyProc(char parameters[4][100]);