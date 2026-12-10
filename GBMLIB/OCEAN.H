/*Ocean (by Jonathan Dunn)*/
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stddef.h>

/*RoboCop*/
#define OCEAN_VER_RC1			1
/*RoboCop 2*/
#define OCEAN_VER_RC2			2
/*Parasol Stars*/
#define OCEAN_VER_PS			3
/*Super James Pond*/
#define OCEAN_VER_POND			4
/*Jurassic Park*/
#define OCEAN_VER_JP1			5
/*Jurassic Park Part 2: The Chaos Continues*/
#define OCEAN_VER_JP2			6
/*Mr. Nutz*/
#define OCEAN_VER_NUTZ			7
/*Beauty and the Beast: A Board Game Adventure*/
#define OCEAN_VER_BB			8

enum OceanEventTypes
{
	OCEAN_EVENT_UNKNOWN0 = 0,
	OCEAN_EVENT_LOOP,
	OCEAN_EVENT_TRANSPOSE,
	OCEAN_EVENT_JUMP,
	OCEAN_EVENT_STOP,
	OCEAN_EVENT_EXIT,
	OCEAN_EVENT_AUTO_LEN_ON,
	OCEAN_EVENT_AUTO_LEN_OFF,
	OCEAN_EVENT_TIE,
	OCEAN_EVENT_REST,
	OCEAN_EVENT_GLIDE_ON,
	OCEAN_EVENT_GLIDE_OFF,
	OCEAN_EVENT_EFFECT_ON,
	OCEAN_EVENT_EFFECT_OFF,
	OCEAN_EVENT_VIBRATO_ON,
	OCEAN_EVENT_VIBRATO_OFF,
	OCEAN_EVENT_ARP_ON,
	OCEAN_EVENT_ARP_OFF,
	OCEAN_EVENT_ENV,
	OCEAN_EVENT_DRUM,
	OCEAN_EVENT_POKE,
	OCEAN_EVENT_WAVEFORM,
	OCEAN_EVENT_TEMP_WAVEFORM,
	OCEAN_EVENT_OLD_WAVEFORM,
	OCEAN_EVENT_DUTY,
	OCEAN_EVENT_SWEEP,
	OCEAN_EVENT_HWREGS,
	OCEAN_EVENT_GLOBAL_TRANSPOSE,
	OCEAN_EVENT_ENV_SEQ,
	OCEAN_EVENT_LONG,
	OCEAN_EVENT_ENV_HOLD,
	OCEAN_EVENT_DUTY1,
	OCEAN_EVENT_DUTY2,
	OCEAN_EVENT_DUTY3,
	OCEAN_EVENT_DUTY4,
	OCEAN_EVENT_OLD_MODE,
	OCEAN_EVENT_TEMPO,
	OCEAN_EVENT_HOLD_ON,
	OCEAN_EVENT_STOP_ALL,
};

unsigned int OCEAN_STATUS_NOTE_MIN;
unsigned int OCEAN_STATUS_NOTE_MAX;
unsigned int OCEAN_STATUS_SEQ_MIN;
unsigned int OCEAN_STATUS_SEQ_MAX;
unsigned int OCEAN_STATUS_NOTE_LEN_MIN;
unsigned int OCEAN_STATUS_NOTE_LEN_MAX;
unsigned int OCEAN_STATUS_NOISE;

unsigned int EventMap[256];

/*Function prototypes*/
void OcnProc(int bank, char parameters[4][100]);