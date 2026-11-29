/*Wizard*/
#include <stdio.h>
#include <string.h>
#include <direct.h>
#include <stdlib.h>
#include <stddef.h>

#define WIZARD_VER_STD		1

enum WizardEventTypes
{
	WIZARD_EVENT_UNKNOWN0 = 0,
	WIZARD_EVENT_NOP,
	WIZARD_EVENT_STOP,
	WIZARD_EVENT_VOL,
	WIZARD_EVENT_REPEAT_START,
	WIZARD_EVENT_REPEAT_END,
	WIZARD_EVENT_WAVEFORM,
	WIZARD_EVENT_JUMP,
	WIZARD_EVENT_CALL,
	WIZARD_EVENT_RETURN,
	WIZARD_EVENT_VOL_ENV,
	WIZARD_EVENT_PITCH_ENV,
	WIZARD_EVENT_PAN_L,
	WIZARD_EVENT_PAN_R,
	WIZARD_EVENT_PAN_LR,
	WIZARD_EVENT_DUTY,
};

unsigned int WIZARD_STATUS_NOTE_MIN;
unsigned int WIZARD_STATUS_NOTE_MAX;
unsigned int WIZARD_STATUS_RAW_NOTE;
unsigned int WIZARD_STATUS_TIE;
unsigned int WIZARD_STATUS_REST;

unsigned int EventMap[256];

/*Function prototypes*/
void WizardProc(int bank);