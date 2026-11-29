/*Alberto José González (Bit-Managers)*/
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stddef.h>

/*Pop Up*/
#define AJG_VER_POPUP		1
/*Cool Ball (Pop Up US)*/
#define AJG_VER_POPUPU		2
/*Bomb Jack*/
#define AJG_VER_BJ			3
/*The Adventures of Pinocchio (Prototype)*/
#define AJG_VER_PINO		4
/*Astérix*/
#define AJG_VER_AST			5
/*Metal Masters*/
#define AJG_VER_MM			6
/*The Smurfs*/
#define AJG_VER_SMURF1		7
/*Astérix & Obélix (GB)*/
#define AJG_VER_OB			8
/*Astérix & Obélix (GBC)*/
#define AJG_VER_OBC			9
/*Spirou*/
#define AJG_VER_SPIR		10
/*Lucky Luke*/
#define AJG_VER_LL			11
/*Die Maus*/
#define AJG_VER_MAUS		12
/*Turok: Battle of the Bionosaurs*/
#define AJG_VER_TUROK1		13
/*Turok 2: Seeds of Evil*/
#define AJG_VER_TUROK2		14
/*Sylvester and Tweety: Breakfast on the Run*/
#define AJG_VER_SYL			15
/*Ronaldo V-Football*/
#define AJG_VER_RON			16
/*Turok: Rage Wars*/
#define AJG_VER_TUROKR		17
/*Radikal Bikers (Prototype)*/
#define AJG_VER_RB			18
/*Baby Felix: Halloween*/
#define AJG_VER_BF			19

enum AJGEventTypes
{
	AJG_EVENT_UNKNOWN0 = 0,
	AJG_EVENT_NOP,
	AJG_EVENT_GLIDE_ON,
	AJG_EVENT_RELEASE,
	AJG_EVENT_ARP_OFF,
	AJG_EVENT_SLIDE,
	AJG_EVENT_BEND_ON,
	AJG_EVENT_BEND_OFF,
	AJG_EVENT_VIBRATO_ON,
	AJG_EVENT_VIBRATO_OFF,
	AJG_EVENT_MASK_A,
	AJG_EVENT_MASK_B,
	AJG_EVENT_MASK_AB,
	AJG_EVENT_TIE,
	AJG_EVENT_REST,
	AJG_EVENT_STOP_ALL,
	AJG_EVENT_CHORUS_ON,
	AJG_EVENT_CHORUS_OFF,
	AJG_EVENT_STOP,
	AJG_EVENT_GLIDE_OFF,
	AJG_EVENT_GLOBAL_TRANSPOSE,
	AJG_EVENT_NEXT,
	AJG_EVENT_ATTEN,
	AJG_EVENT_NOTE_LEN_ABS,
	AJG_EVENT_NOTE_OFF,
	AJG_EVENT_NOISE_HIT1,
	AJG_EVENT_PAN_R,
	AJG_EVENT_PAN_L,
	AJG_EVENT_PAN_LR,
	AJG_EVENT_DUTY1,
	AJG_EVENT_DUTY2,
	AJG_EVENT_DUTY3,
	AJG_EVENT_NOISE_HIT2,
	AJG_EVENT_PROG_CHANGE,
	AJG_EVENT_SFX,
	AJG_EVENT_ARP,
	AJG_EVENT_VOL,
	AJG_EVENT_VOLENV,
	AJG_EVENT_NOTE_LEN,
	AJG_EVENT_ORDER_JUMP,
	AJG_EVENT_DRUMS,
	AJG_EVENT_HWENV,
	AJG_EVENT_AUTOPAN,
	AJG_EVENT_AUTODUTY,
	AJG_EVENT_WAVEFORM,
	AJG_EVENT_LOCAL_TRANSPOSE,
	AJG_EVENT_PAT_GOTO,
	AJG_EVENT_PAT_CALL,
	AJG_EVENT_NOISE_SEQ2,
	AJG_EVENT_NOISE_SEQ3,
	AJG_EVENT_NOISE_HIT7,
	AJG_EVENT_TIE2,
	AJG_EVENT_DRUMS_ON,
	AJG_EVENT_DRUMS_OFF,
	AJG_EVENT_FADE_ON,
	AJG_EVENT_FADE_OFF,
	AJG_EVENT_CALL_CODE,
	AJG_EVENT_ENV_DIV,
	AJG_EVENT_NOTE_PAN,
	AJG_EVENT_ECHO_ON,
	AJG_EVENT_ECHO_OFF,
	AJG_EVENT_REPEAT_END,
	AJG_EVENT_VOL_ABS,
	AJG_EVENT_SLIDE_UP,
	AJG_EVENT_SLIDE_DOWN,
	AJG_EVENT_REPEAT_START,
	AJG_EVENT_NOTE_HOOK,
	AJG_EVENT_GLISS1,
	AJG_EVENT_GLISS2,
	AJG_EVENT_GLISS3,
	AJG_EVENT_GLISS_OFF,
	AJG_EVENT_PINGPONG_ON,
	AJG_EVENT_PINGPONG_OFF,
	AJG_EVENT_DUTY4,
	AJG_EVENT_ARP_INLINE,
};

unsigned int AJG_STATUS_NOTE_MIN;
unsigned int AJG_STATUS_NOTE_MAX;
unsigned int AJG_STATUS_PROG_CHANGE_MIN;
unsigned int AJG_STATUS_PROG_CHANGE_MAX;
unsigned int AJG_STATUS_SFX_MIN;
unsigned int AJG_STATUS_SFX_MAX;
unsigned int AJG_STATUS_ARP_MIN;
unsigned int AJG_STATUS_ARP_MAX;
unsigned int AJG_STATUS_VOL_MIN;
unsigned int AJG_STATUS_VOL_MAX;
unsigned int AJG_STATUS_VOLENV_MIN;
unsigned int AJG_STATUS_VOLENV_MAX;
unsigned int AJG_STATUS_NOTE_LEN_MIN;
unsigned int AJG_STATUS_NOTE_LEN_MAX;
unsigned int AJG_STATUS_REPEAT_START_MIN;
unsigned int AJG_STATUS_REPEAT_START_MAX;

unsigned int EventMap[256];

/*Function prototypes*/
void AJGProc(int bank, char parameters[4][100]);