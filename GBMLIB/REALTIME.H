/*David Warhol (Realtime Associates)*/
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stddef.h>

#define RTA_VER_STD				1

enum RTAEventTypes
{
	RTA_EVENT_JUMP,
	RTA_EVENT_STOP,
};

unsigned int EventMap[256];

/*Function prototypes*/
void RTAProc(int bank);