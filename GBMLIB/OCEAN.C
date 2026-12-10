/*Ocean (by Jonathan Dunn)*/
#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include <string.h>
#include <stddef.h>
#include "SHARED.H"
#include "OCEAN.H"

#define bankSize 16384

FILE* rom, * mid;
long bank;
long offset;
long tablePtrLoc;
long tableOffset;
long seqPtrLoc;
long seqOffset;
long lenTablesStart;
int i, j;
char outfile[1000000];
int songNum;
long curPtr;
long seqPtrs[4];
long songPtr;
long bankAmt;
int curVol;
int drvVers;
int foundTable;
int songTempo;
int curInst;
int progBank;
int bnk;

int multiBanks;
int curBank;

char folderName[100];

const char OcnTable1FindA[7] = { 0x26, 0x00, 0x29, 0x29, 0x29, 0x7D, 0xC6 };
const char OcnTable1FindB[10] = { 0x26, 0x00, 0x5D, 0x54, 0x29, 0x29, 0x29, 0x19, 0x7D, 0xC6 };
const char OcnTable1FindC[7] = { 0x26, 0x00, 0x29, 0x29, 0x29, 0x7D, 0x11 };
const char OcnTable1FindD[4] = { 0x29, 0x19, 0x7D, 0xC6 };
const char OcnTable2FindA[6] = { 0x2B, 0x72, 0x2B, 0x73, 0x87, 0xC6 };
const char OcnTable2FindB[8] = { 0x2B, 0x72, 0x2B, 0x73, 0x5F, 0x16, 0x00, 0x21 };
const char OcnTable2FindC[5] = { 0x2B, 0x72, 0x2B, 0x73, 0x11 };
const char OcnTable2FindD[9] = { 0x2B, 0x72, 0x2B, 0x73, 0x26, 0x00, 0x6F, 0x29, 0x11 };
const char OcnTable2FindE[7] = { 0x2B, 0x72, 0x2B, 0x73, 0x87, 0x5F, 0xFA };

unsigned char* romData;
unsigned char* multiMidData[8];
unsigned char* midData;

unsigned char* ctrlMidData;

long midLength;

/*Function prototypes*/
unsigned short ReadLE16(unsigned char* Data);
unsigned short ReadBE16(unsigned char* Data);
void Write8B(unsigned char* buffer, unsigned int value);
void WriteBE32(unsigned char* buffer, unsigned long value);
void WriteBE24(unsigned char* buffer, unsigned long value);
void WriteBE16(unsigned char* buffer, unsigned int value);
unsigned int WriteNoteEvent(unsigned char* buffer, unsigned int pos, unsigned int note, int length, int delay, int firstNote, int curChan, int inst);
unsigned int WriteNoteEventAltOn(unsigned char* buffer, unsigned int pos, unsigned int note, int length, int delay, int firstNote, int curChan, int inst);
unsigned int WriteNoteEventAltOff(unsigned char* buffer, unsigned int pos, unsigned int note, int length, int delay, int firstNote, int curChan, int inst);
int WriteDeltaTime(unsigned char* buffer, unsigned int pos, unsigned int value);
void Ocnsong2mid();
void OcnNutzSong2mid();
int OceanEnvVel(int chan, int env, int fallback, long lenTicks, int tempoBpm);

void OcnProc(int bank, char parameters[4][100])
{
	drvVers = OCEAN_VER_RC1;
	curInst = 0;
	curVol = 120;
	foundTable = 0;
	progBank = 0;

	bnk = bank;

	if (bank < 0x02)
	{
		bank = 0x02;
	}

	bankAmt = bankSize;

	if (parameters[0][0] != 0)
	{
		drvVers = strtol(parameters[0], NULL, 16);
	}

	fseek(rom, 0, SEEK_SET);
	romData = (unsigned char*)malloc(bankSize * 2);
	fread(romData, 1, bankSize, rom);
	fseek(rom, ((bank - 1) * bankSize), SEEK_SET);
	fread(romData + bankSize, 1, bankSize, rom);

	/*Try to search the bank for song pattern table loader*/
	for (i = bankSize; i < (bankSize * 2); i++)
	{
		if ((!memcmp(&romData[i], OcnTable1FindC, 7)) && foundTable == 0)
		{
			tablePtrLoc = i + 7;
			printf("Found pointer to song table at address 0x%04X!\n", tablePtrLoc);
			tableOffset = ReadLE16(&romData[tablePtrLoc]);
			printf("Song table starts at 0x%04X...\n", tableOffset);
			foundTable = 1;
			break;
		}
	}


	/*Try to search the bank for song pattern table loader*/
	for (i = bankSize; i < (bankSize * 2); i++)
	{
		if ((!memcmp(&romData[i], OcnTable1FindB, 10)) && foundTable == 0)
		{
			tablePtrLoc = i + 10;
			printf("Found pointer to song table at address 0x%04X!\n", tablePtrLoc);
			tableOffset = romData[tablePtrLoc] + (romData[tablePtrLoc + 4] * 0x100);
			printf("Song table starts at 0x%04X...\n", tableOffset);
			foundTable = 1;
			break;
		}
	}

	/*Try to search the bank for song pattern table loader*/
	for (i = bankSize; i < (bankSize * 2); i++)
	{
		if ((!memcmp(&romData[i], OcnTable1FindD, 4)) && foundTable == 0)
		{
			tablePtrLoc = i + 4;
			printf("Found pointer to song table at address 0x%04X!\n", tablePtrLoc);
			tableOffset = romData[tablePtrLoc] + (romData[tablePtrLoc + 4] * 0x100);
			printf("Song table starts at 0x%04X...\n", tableOffset);
			foundTable = 1;
			break;
		}
	}

	/*Try to search the bank for song pattern table loader*/
	if (drvVers != OCEAN_VER_NUTZ)
	{
		for (i = bankSize; i < (bankSize * 2); i++)
		{
			if ((!memcmp(&romData[i], OcnTable1FindA, 7)) && foundTable == 0)
			{
				tablePtrLoc = i + 7;
				printf("Found pointer to song table at address 0x%04X!\n", tablePtrLoc);
				tableOffset = romData[tablePtrLoc] + (romData[tablePtrLoc + 4] * 0x100);
				printf("Song table starts at 0x%04X...\n", tableOffset);
				foundTable = 1;
				break;
			}
		}
	}

	/*Try to search the bank for song pattern table loader*/
	for (i = 0; i < bankSize; i++)
	{
		if ((!memcmp(&romData[i], OcnTable1FindB, 10)) && foundTable == 0)
		{
			tablePtrLoc = bankAmt + i + 10;
			printf("Found pointer to song table at address 0x%04X!\n", tablePtrLoc);
			tableOffset = romData[tablePtrLoc] + (romData[tablePtrLoc + 4] * 0x100);
			printf("Song table starts at 0x%04X...\n", tableOffset);
			foundTable = 1;
			break;
		}
	}


	/*Now try to search the bank for sequence table loader*/

	/*Method 1 - RoboCop*/
	for (i = bankSize; i < (bankSize * 2); i++)
	{
		if (!memcmp(&romData[i], OcnTable2FindA, 6))
		{
			seqPtrLoc = i + 6;
			printf("Found pointer to sequence table at address 0x%04X!\n", seqPtrLoc);
			seqOffset = romData[seqPtrLoc] + (romData[seqPtrLoc + 3] * 0x100);
			printf("Sequence table starts at 0x%04X...\n", seqOffset);
			break;

		}
	}

	/*Method 2 - RoboCop 2*/
	for (i = bankSize; i < (bankSize * 2); i++)
	{
		if (!memcmp(&romData[i], OcnTable2FindB, 8))
		{
			seqPtrLoc = i + 8;
			printf("Found pointer to sequence table at address 0x%04X!\n", seqPtrLoc);
			seqOffset = ReadLE16(&romData[seqPtrLoc]);
			printf("Sequence table starts at 0x%04X...\n", seqOffset);
			break;

		}
	}

	/*Method 3 - Beauty and the Beast*/
	for (i = bankSize; i < (bankSize * 2); i++)
	{
		if (!memcmp(&romData[i], OcnTable2FindC, 5))
		{
			seqPtrLoc = i + 5;
			printf("Found pointer to sequence table at address 0x%04X!\n", seqPtrLoc);
			seqOffset = ReadLE16(&romData[seqPtrLoc]);
			printf("Sequence table starts at 0x%04X...\n", seqOffset);
			break;

		}
	}

	/*Method 4 - Parasol Stars*/
	for (i = bankSize; i < (bankSize * 2); i++)
	{
		if (!memcmp(&romData[i], OcnTable2FindD, 9))
		{
			seqPtrLoc = i + 9;
			printf("Found pointer to sequence table at address 0x%04X!\n", seqPtrLoc);
			seqOffset = ReadLE16(&romData[seqPtrLoc]);
			printf("Sequence table starts at 0x%04X...\n", seqOffset);
			break;

		}
	}

	/*Method 5 - Super James Pond*/
	for (i = bankSize; i < (bankSize * 2); i++)
	{
		if (!memcmp(&romData[i], OcnTable2FindE, 7))
		{
			seqPtrLoc = i + 11;
			printf("Found pointer to sequence table at address 0x%04X!\n", seqPtrLoc);
			seqOffset = romData[seqPtrLoc] + (romData[seqPtrLoc + 3] * 0x100);
			printf("Sequence table starts at 0x%04X...\n", seqOffset);
			break;

		}
	}

	if (tableOffset != NULL)
	{
		songNum = 1;
		i = tableOffset;

		if (drvVers == OCEAN_VER_RC1 || drvVers == OCEAN_VER_RC2 || drvVers == OCEAN_VER_PS || drvVers == OCEAN_VER_POND || drvVers == OCEAN_VER_BB)
		{
			while (i != seqOffset && ReadLE16(&romData[i]) > bankSize)
			{
				seqPtrs[0] = ReadLE16(&romData[i]);
				printf("Song %i channel 1: 0x%04X\n", songNum, seqPtrs[0]);
				seqPtrs[1] = ReadLE16(&romData[i + 2]);
				printf("Song %i channel 2: 0x%04X\n", songNum, seqPtrs[1]);
				seqPtrs[2] = ReadLE16(&romData[i + 4]);
				printf("Song %i channel 3: 0x%04X\n", songNum, seqPtrs[2]);
				seqPtrs[3] = ReadLE16(&romData[i + 6]);
				printf("Song %i channel 4: 0x%04X\n", songNum, seqPtrs[3]);
				Ocnsong2mid();
				songNum++;
				i += 8;
			}
		}

		else if (drvVers == OCEAN_VER_JP1 || drvVers == OCEAN_VER_JP2)
		{
			while (i != seqOffset && ReadLE16(&romData[i]) > bankSize)
			{
				seqPtrs[0] = ReadLE16(&romData[i]);
				printf("Song %i channel 1: 0x%04X\n", songNum, seqPtrs[0]);
				seqPtrs[1] = ReadLE16(&romData[i + 2]);
				printf("Song %i channel 2: 0x%04X\n", songNum, seqPtrs[1]);
				seqPtrs[2] = ReadLE16(&romData[i + 4]);
				printf("Song %i channel 3: 0x%04X\n", songNum, seqPtrs[2]);
				seqPtrs[3] = ReadLE16(&romData[i + 6]);
				printf("Song %i channel 4: 0x%04X\n", songNum, seqPtrs[3]);
				songTempo = romData[i + 8];
				printf("Song %i tempo: %i\n", songNum, songTempo);
				Ocnsong2mid();
				songNum++;
				i += 9;
			}

		}

		else if (drvVers == OCEAN_VER_NUTZ)
		{
			i = tableOffset;
			songNum = 1;
			while (ReadLE16(&romData[i + 1]) != 0)
			{
				songTempo = romData[i];
				printf("Song %i tempo: %i\n", songNum, songTempo);
				songPtr = ReadLE16(&romData[i + 1]);
				printf("Song %i location: 0x%04X\n", songNum, songPtr);
				OcnNutzSong2mid();
				songNum++;
				i += 3;
			}
		}
	}

	free(romData);

}

/*Approximate the hardware volume of one note as a MIDI velocity.
chan 0, 1, 3: env is an NRx2 value (bits 7-4 start volume, bit 3 direction, bits 2-0 step period in 1/64 s).
The envelope is run in 1/64 s steps over the note's length (at most OCEAN_ENV_WINDOW seconds) and averaged.
chan 2: env is an NR32 value (bits 6-5: 0 = mute, 1 = 100%, 2 = 50%, 3 = 25%); old-style 1/2/3 values are also accepted.
The level (0-15 amplitude) is mapped with a square root, since MIDI synths treat velocity as roughly squared amplitude.*/
#define OCEAN_ENV_WINDOW 0.5

int OceanEnvVel(int chan, int env, int fallback, long lenTicks, int tempoBpm)
{
	double seconds;
	double sum;
	double avg;
	int steps;
	int level;
	int period;
	int vel;
	int k;

	/*No ENV command yet*/
	if (env < 0)
	{
		return fallback;
	}

	if (chan == 2)
	{
		switch ((env & 0x60) ? ((env >> 5) & 3) : (env & 3))
		{
		case 1:
			return 127;
		case 2:
			return 90;
		case 3:
			return 64;
		default:
			return 1;
		}
	}

	/*Top five bits clear = DAC off*/
	if ((env & 0xF8) == 0)
	{
		return 1;
	}

	if (tempoBpm < 1)
	{
		tempoBpm = 1;
	}
	seconds = (double)lenTicks * 60.0 / ((double)tempoBpm * 120.0);
	if (seconds > OCEAN_ENV_WINDOW)
	{
		seconds = OCEAN_ENV_WINDOW;
	}
	steps = (int)(seconds * 64.0 + 0.5);
	if (steps < 1)
	{
		steps = 1;
	}

	level = (env & 0xF0) >> 4;
	period = env & 0x07;
	sum = 0;
	for (k = 0; k < steps; k++)
	{
		sum += level;
		if (period != 0 && ((k + 1) % period) == 0)
		{
			if (env & 0x08)
			{
				if (level < 15)
				{
					level++;
				}
			}
			else if (level > 0)
			{
				level--;
			}
		}
	}
	avg = sum / steps;

	vel = (int)(127.0 * sqrt(avg / 15.0) + 0.5);
	if (vel < 1)
	{
		vel = 1;
	}
	if (vel > 127)
	{
		vel = 127;
	}
	return vel;
}

/*Convert the song data to MIDI*/
void Ocnsong2mid()
{
	static const char* TRK_NAMES[4] = { "Square 1", "Square 2", "Wave", "Noise" };
	unsigned char command[4];
	int curTrack = 0;
	int curNote = 0;
	int tempNote = 0;
	unsigned int curNotes[4];
	int curNoteLen = 0;
	int curNoteLens[4];
	int curDelay = 0;
	int curDelays[4];
	int ctrlDelay = 0;
	int masterDelay = 0;
	int masterDelays[4];
	int autoLens[4] = { 0, 0, 0, 0 };
	int autoLenAmts[4] = { 1, 1, 1, 1 };
	int seqEnd = 0;
	int tracksEnd[4] = { 0, 0, 0, 0 };
	int songEnd = 0;
	unsigned int seqPos = 0;
	unsigned int seqPosM[4];
	unsigned int patPos;
	unsigned int patPosM[4];
	unsigned int noteLensPtr;
	unsigned int romPos = 0;
	unsigned int midPos = 0;
	unsigned int midPosM[4];
	long ctrlMidPos = 0;
	long midTrackBase = 0;
	long ctrlMidTrackBase = 0;
	long tempPos = 0;
	int valSize = 0;
	long trackSize = 0;
	long trackSizes[4];
	long ctrlTrackSize = 0;
	int initTempo = 0;
	int tempo = 150;
	long jumpPos = 0;
	long jumpPosEnd = 0;
	int curVols[4];
	int curEnvs[4];
	int holdNote = 0;
	int holdNotes[4];
	int transpose = 0;
	int transposes[4];
	int trackCnt = 4;
	int ticks = 120;
	int k = 0;
	int firstNote = 0;
	int firstNotes[4];
	long seqTime = 0;
	int curInsts[4];
	int prevNotes[4];
	int tie;
	int seqStart[4];
	int inSeq[4] = { 0, 0, 0, 0 };
	int seqTimes[4] = { 0, 0, 0, 0 };
	int pitchBend[4] = { 0, 0, 0, 0 };
	int longLens[4] = { 0, 0, 0, 0 };
	int noteMode;
	int tempoMarker;
	unsigned char lowNibble = 0;
	unsigned char highNibble = 0;

	for (curTrack = 0; curTrack < trackCnt; curTrack++)
	{
		midPosM[curTrack] = 0;
	}

	if (multiBanks != 0)
	{
		snprintf(folderName, sizeof(folderName), "Bank %i", (curBank + 1));
		_mkdir(folderName);
	}

	midLength = 0x10000;

	ctrlMidData = (unsigned char*)malloc(midLength);

	for (j = 0; j < trackCnt; j++)
	{
		multiMidData[j] = (unsigned char*)malloc(midLength);
	}

	ctrlMidData = (unsigned char*)malloc(midLength);

	for (j = 0; j < midLength; j++)
	{
		for (k = 0; k < trackCnt; k++)
		{
			multiMidData[k][j] = 0;
		}

		ctrlMidData[j] = 0;
	}

	for (j = 0; j < midLength; j++)
	{
		for (k = 0; k < trackCnt; k++)
		{
			multiMidData[k][j] = 0;
		}

		ctrlMidData[j] = 0;
	}

	if (multiBanks == 0)
	{
		sprintf(outfile, "song%d.mid", songNum);
	}
	else
	{
		sprintf(outfile, "Bank %i/song%d.mid", (curBank + 1), songNum);
	}
	if ((mid = fopen(outfile, "wb")) == NULL)
	{
		printf("ERROR: Unable to write to file song%i.mid!\n", songNum);
		exit(2);
	}
	else
	{
		/*Write MIDI header with "MThd"*/
		WriteBE32(&ctrlMidData[ctrlMidPos], 0x4D546864);
		WriteBE32(&ctrlMidData[ctrlMidPos + 4], 0x00000006);
		ctrlMidPos += 8;

		WriteBE16(&ctrlMidData[ctrlMidPos], 0x0001);
		WriteBE16(&ctrlMidData[ctrlMidPos + 2], trackCnt + 1);
		WriteBE16(&ctrlMidData[ctrlMidPos + 4], ticks);
		ctrlMidPos += 6;

		/*Write initial MIDI information for "control" track*/
		WriteBE32(&ctrlMidData[ctrlMidPos], 0x4D54726B);
		ctrlMidPos += 8;
		ctrlMidTrackBase = ctrlMidPos;

		/*Set channel name (blank)*/
		WriteDeltaTime(ctrlMidData, ctrlMidPos, 0);
		ctrlMidPos++;
		WriteBE16(&ctrlMidData[ctrlMidPos], 0xFF03);
		Write8B(&ctrlMidData[ctrlMidPos + 2], 0);
		ctrlMidPos += 2;

		/*Set initial tempo*/

		if (drvVers == OCEAN_VER_JP1)
		{
			if (songTempo <= 1)
			{
				tempo = 80;
			}
			else
			{
				tempo = (60 - (songTempo + 1)) * 1.9;
			}
		}
		else if (drvVers == OCEAN_VER_JP2)
		{
			tempo = 0xFFFF / (songTempo + 1) / 80;
		}
		WriteDeltaTime(ctrlMidData, ctrlMidPos, 0);
		ctrlMidPos++;
		WriteBE32(&ctrlMidData[ctrlMidPos], 0xFF5103);
		ctrlMidPos += 4;

		WriteBE24(&ctrlMidData[ctrlMidPos], 60000000 / tempo);
		ctrlMidPos += 3;

		/*Set time signature*/
		WriteDeltaTime(ctrlMidData, ctrlMidPos, 0);
		ctrlMidPos++;
		WriteBE24(&ctrlMidData[ctrlMidPos], 0xFF5804);
		ctrlMidPos += 3;
		WriteBE32(&ctrlMidData[ctrlMidPos], 0x04021808);
		ctrlMidPos += 4;

		/*Set key signature*/
		WriteDeltaTime(ctrlMidData, ctrlMidPos, 0);
		ctrlMidPos++;
		WriteBE24(&ctrlMidData[ctrlMidPos], 0xFF5902);
		ctrlMidPos += 4;

		switch (drvVers)
		{
		case OCEAN_VER_RC1:
			/*Fall-through*/
		case OCEAN_VER_POND:
		default:
			OCEAN_STATUS_NOTE_MIN = 0x00;
			OCEAN_STATUS_NOTE_MAX = 0x7F;
			OCEAN_STATUS_SEQ_MIN = 0x00;
			OCEAN_STATUS_SEQ_MAX = 0x7F;
			EventMap[0x80] = OCEAN_EVENT_LOOP;
			EventMap[0x82] = OCEAN_EVENT_TRANSPOSE;
			EventMap[0x84] = OCEAN_EVENT_JUMP;
			EventMap[0x86] = OCEAN_EVENT_STOP;
			EventMap[0x88] = OCEAN_EVENT_AUTO_LEN_ON;
			EventMap[0x8A] = OCEAN_EVENT_AUTO_LEN_OFF;
			EventMap[0x8C] = OCEAN_EVENT_TIE;
			EventMap[0x8E] = OCEAN_EVENT_REST;
			EventMap[0x90] = OCEAN_EVENT_GLIDE_ON;
			EventMap[0x92] = OCEAN_EVENT_GLIDE_OFF;
			EventMap[0x94] = OCEAN_EVENT_EFFECT_ON;
			EventMap[0x96] = OCEAN_EVENT_EFFECT_OFF;
			EventMap[0x98] = OCEAN_EVENT_VIBRATO_ON;
			EventMap[0x9A] = OCEAN_EVENT_VIBRATO_OFF;
			EventMap[0x9C] = OCEAN_EVENT_ARP_ON;
			EventMap[0x9E] = OCEAN_EVENT_ARP_OFF;
			EventMap[0xA0] = OCEAN_EVENT_ENV;
			EventMap[0xA2] = OCEAN_EVENT_DRUM;
			EventMap[0xA4] = OCEAN_EVENT_POKE;
			EventMap[0xA6] = OCEAN_EVENT_WAVEFORM;
			EventMap[0xA8] = OCEAN_EVENT_TEMP_WAVEFORM;
			EventMap[0xAA] = OCEAN_EVENT_OLD_WAVEFORM;
			EventMap[0xAC] = OCEAN_EVENT_DUTY;
			EventMap[0xAE] = OCEAN_EVENT_SWEEP;
			break;
		case OCEAN_VER_RC2:
			OCEAN_STATUS_NOTE_MIN = 0x00;
			OCEAN_STATUS_NOTE_MAX = 0xBF;
			OCEAN_STATUS_SEQ_MIN = 0x00;
			OCEAN_STATUS_SEQ_MAX = 0xBF;
			EventMap[0xC0] = OCEAN_EVENT_LOOP;
			EventMap[0xC2] = OCEAN_EVENT_TRANSPOSE;
			EventMap[0xC4] = OCEAN_EVENT_JUMP;
			EventMap[0xC6] = OCEAN_EVENT_STOP;
			EventMap[0xC8] = OCEAN_EVENT_AUTO_LEN_ON;
			EventMap[0xCA] = OCEAN_EVENT_AUTO_LEN_OFF;
			EventMap[0xCC] = OCEAN_EVENT_TIE;
			EventMap[0xCE] = OCEAN_EVENT_REST;
			EventMap[0xD0] = OCEAN_EVENT_GLIDE_ON;
			EventMap[0xD2] = OCEAN_EVENT_GLIDE_OFF;
			EventMap[0xD4] = OCEAN_EVENT_EFFECT_ON;
			EventMap[0xD6] = OCEAN_EVENT_EFFECT_OFF;
			EventMap[0xD8] = OCEAN_EVENT_VIBRATO_ON;
			EventMap[0xDA] = OCEAN_EVENT_VIBRATO_OFF;
			EventMap[0xDC] = OCEAN_EVENT_ARP_ON;
			EventMap[0xDE] = OCEAN_EVENT_ARP_OFF;
			EventMap[0xE0] = OCEAN_EVENT_ENV;
			EventMap[0xE2] = OCEAN_EVENT_DRUM;
			EventMap[0xE4] = OCEAN_EVENT_POKE;
			EventMap[0xE6] = OCEAN_EVENT_WAVEFORM;
			EventMap[0xE8] = OCEAN_EVENT_TEMP_WAVEFORM;
			EventMap[0xEA] = OCEAN_EVENT_OLD_WAVEFORM;
			EventMap[0xEC] = OCEAN_EVENT_DUTY;
			EventMap[0xEE] = OCEAN_EVENT_SWEEP;
			break;
		case OCEAN_VER_PS:
			OCEAN_STATUS_NOTE_MIN = 0x00;
			OCEAN_STATUS_NOTE_MAX = 0xE9;
			OCEAN_STATUS_SEQ_MIN = 0x00;
			OCEAN_STATUS_SEQ_MAX = 0xE7;
			EventMap[0xE8] = OCEAN_EVENT_LOOP;
			EventMap[0xE9] = OCEAN_EVENT_TRANSPOSE;
			EventMap[0xEA] = OCEAN_EVENT_JUMP;
			EventMap[0xEB] = OCEAN_EVENT_STOP;
			EventMap[0xEC] = OCEAN_EVENT_AUTO_LEN_ON;
			EventMap[0xED] = OCEAN_EVENT_AUTO_LEN_OFF;
			EventMap[0xEE] = OCEAN_EVENT_TIE;
			EventMap[0xEF] = OCEAN_EVENT_REST;
			EventMap[0xF0] = OCEAN_EVENT_GLIDE_ON;
			EventMap[0xF1] = OCEAN_EVENT_GLIDE_OFF;
			EventMap[0xF2] = OCEAN_EVENT_EFFECT_ON;
			EventMap[0xF3] = OCEAN_EVENT_EFFECT_OFF;
			EventMap[0xF4] = OCEAN_EVENT_VIBRATO_ON;
			EventMap[0xF5] = OCEAN_EVENT_VIBRATO_OFF;
			EventMap[0xF6] = OCEAN_EVENT_ARP_ON;
			EventMap[0xF7] = OCEAN_EVENT_ARP_OFF;
			EventMap[0xF8] = OCEAN_EVENT_ENV;
			EventMap[0xF9] = OCEAN_EVENT_DRUM;
			EventMap[0xFA] = OCEAN_EVENT_POKE;
			EventMap[0xFB] = OCEAN_EVENT_WAVEFORM;
			EventMap[0xFC] = OCEAN_EVENT_TEMP_WAVEFORM;
			EventMap[0xFD] = OCEAN_EVENT_OLD_WAVEFORM;
			EventMap[0xFE] = OCEAN_EVENT_DUTY;
			EventMap[0xFF] = OCEAN_EVENT_SWEEP;
			break;
		case OCEAN_VER_JP1:
			OCEAN_STATUS_NOTE_MIN = 0x00;
			OCEAN_STATUS_NOTE_MAX = 0x7F;
			OCEAN_STATUS_SEQ_MIN = 0x00;
			OCEAN_STATUS_SEQ_MAX = 0x7F;
			OCEAN_STATUS_NOTE_LEN_MIN = 0xBF;
			OCEAN_STATUS_NOTE_LEN_MAX = 0xFF;
			EventMap[0x80] = OCEAN_EVENT_LOOP;
			EventMap[0x82] = OCEAN_EVENT_TRANSPOSE;
			EventMap[0x84] = OCEAN_EVENT_JUMP;
			EventMap[0x86] = OCEAN_EVENT_STOP;
			EventMap[0x88] = OCEAN_EVENT_AUTO_LEN_ON;
			EventMap[0x8A] = OCEAN_EVENT_AUTO_LEN_OFF;
			EventMap[0x8C] = OCEAN_EVENT_TIE;
			EventMap[0x8E] = OCEAN_EVENT_REST;
			EventMap[0x90] = OCEAN_EVENT_GLIDE_ON;
			EventMap[0x92] = OCEAN_EVENT_GLIDE_OFF;
			EventMap[0x94] = OCEAN_EVENT_EFFECT_ON;
			EventMap[0x96] = OCEAN_EVENT_EFFECT_OFF;
			EventMap[0x98] = OCEAN_EVENT_VIBRATO_ON;
			EventMap[0x9A] = OCEAN_EVENT_VIBRATO_OFF;
			EventMap[0x9C] = OCEAN_EVENT_ARP_ON;
			EventMap[0x9E] = OCEAN_EVENT_ARP_OFF;
			EventMap[0xA0] = OCEAN_EVENT_ENV;
			EventMap[0xA2] = OCEAN_EVENT_DRUM;
			EventMap[0xA4] = OCEAN_EVENT_POKE;
			EventMap[0xA6] = OCEAN_EVENT_WAVEFORM;
			EventMap[0xA8] = OCEAN_EVENT_TEMP_WAVEFORM;
			EventMap[0xAA] = OCEAN_EVENT_OLD_WAVEFORM;
			EventMap[0xAC] = OCEAN_EVENT_DUTY;
			EventMap[0xAE] = OCEAN_EVENT_SWEEP;
			EventMap[0xB0] = OCEAN_EVENT_GLOBAL_TRANSPOSE;
			EventMap[0xB2] = OCEAN_EVENT_ENV_SEQ;
			break;
		case OCEAN_VER_JP2:
			OCEAN_STATUS_NOTE_MIN = 0x00;
			OCEAN_STATUS_NOTE_MAX = 0x7F;
			OCEAN_STATUS_SEQ_MIN = 0x00;
			OCEAN_STATUS_SEQ_MAX = 0x7F;
			OCEAN_STATUS_NOTE_LEN_MIN = 0xBF;
			OCEAN_STATUS_NOTE_LEN_MAX = 0xFF;
			OCEAN_STATUS_NOISE = 0x60;
			EventMap[0x80] = OCEAN_EVENT_LOOP;
			EventMap[0x82] = OCEAN_EVENT_TRANSPOSE;
			EventMap[0x84] = OCEAN_EVENT_JUMP;
			EventMap[0x86] = OCEAN_EVENT_STOP;
			EventMap[0x88] = OCEAN_EVENT_AUTO_LEN_ON;
			EventMap[0x8A] = OCEAN_EVENT_AUTO_LEN_OFF;
			EventMap[0x8C] = OCEAN_EVENT_LONG;
			EventMap[0x8E] = OCEAN_EVENT_REST;
			EventMap[0x90] = OCEAN_EVENT_GLIDE_ON;
			EventMap[0x92] = OCEAN_EVENT_GLIDE_OFF;
			EventMap[0x94] = OCEAN_EVENT_EFFECT_ON;
			EventMap[0x96] = OCEAN_EVENT_EFFECT_OFF;
			EventMap[0x98] = OCEAN_EVENT_VIBRATO_ON;
			EventMap[0x9A] = OCEAN_EVENT_VIBRATO_OFF;
			EventMap[0x9C] = OCEAN_EVENT_ARP_ON;
			EventMap[0x9E] = OCEAN_EVENT_ARP_OFF;
			EventMap[0xA0] = OCEAN_EVENT_ENV;
			EventMap[0xA2] = OCEAN_EVENT_DRUM;
			EventMap[0xA4] = OCEAN_EVENT_POKE;
			EventMap[0xA6] = OCEAN_EVENT_WAVEFORM;
			EventMap[0xA8] = OCEAN_EVENT_TEMP_WAVEFORM;
			EventMap[0xAA] = OCEAN_EVENT_OLD_WAVEFORM;
			EventMap[0xAC] = OCEAN_EVENT_DUTY;
			EventMap[0xAE] = OCEAN_EVENT_SWEEP;
			EventMap[0xB0] = OCEAN_EVENT_GLOBAL_TRANSPOSE;
			EventMap[0xB2] = OCEAN_EVENT_ENV_SEQ;
			EventMap[0xB4] = OCEAN_EVENT_ENV_HOLD;
			EventMap[0xB6] = OCEAN_EVENT_DUTY1;
			EventMap[0xB8] = OCEAN_EVENT_DUTY2;
			EventMap[0xBA] = OCEAN_EVENT_DUTY3;
			EventMap[0xBC] = OCEAN_EVENT_DUTY4;
			EventMap[0xBE] = OCEAN_EVENT_OLD_MODE;
			break;
		case OCEAN_VER_NUTZ:
			OCEAN_STATUS_NOTE_MIN = 0x00;
			OCEAN_STATUS_NOTE_MAX = 0x80;
			OCEAN_STATUS_NOTE_LEN_MIN = 0xBF;
			OCEAN_STATUS_NOTE_LEN_MAX = 0xFF;
			OCEAN_STATUS_NOISE = 0x60;
			EventMap[0x80] = OCEAN_EVENT_TRANSPOSE;
			EventMap[0x81] = OCEAN_EVENT_JUMP;
			EventMap[0x82] = OCEAN_EVENT_STOP;
			EventMap[0x83] = OCEAN_EVENT_AUTO_LEN_ON;
			EventMap[0x84] = OCEAN_EVENT_AUTO_LEN_OFF;
			EventMap[0x85] = OCEAN_EVENT_LONG;
			EventMap[0x86] = OCEAN_EVENT_REST;
			EventMap[0x87] = OCEAN_EVENT_GLIDE_ON;
			EventMap[0x88] = OCEAN_EVENT_GLIDE_OFF;
			EventMap[0x89] = OCEAN_EVENT_EFFECT_ON;
			EventMap[0x8A] = OCEAN_EVENT_EFFECT_OFF;
			EventMap[0x8B] = OCEAN_EVENT_VIBRATO_ON;
			EventMap[0x8C] = OCEAN_EVENT_VIBRATO_OFF;
			EventMap[0x8D] = OCEAN_EVENT_ARP_ON;
			EventMap[0x8E] = OCEAN_EVENT_ARP_OFF;
			EventMap[0x8F] = OCEAN_EVENT_ENV;
			EventMap[0x90] = OCEAN_EVENT_DRUM;
			EventMap[0x91] = OCEAN_EVENT_POKE;
			EventMap[0x92] = OCEAN_EVENT_WAVEFORM;
			EventMap[0x93] = OCEAN_EVENT_TEMP_WAVEFORM;
			EventMap[0x94] = OCEAN_EVENT_OLD_WAVEFORM;
			EventMap[0x95] = OCEAN_EVENT_DUTY;
			EventMap[0x96] = OCEAN_EVENT_SWEEP;
			EventMap[0x97] = OCEAN_EVENT_GLOBAL_TRANSPOSE;
			EventMap[0x98] = OCEAN_EVENT_ENV_SEQ;
			EventMap[0x99] = OCEAN_EVENT_ENV_HOLD;
			EventMap[0x9A] = OCEAN_EVENT_DUTY1;
			EventMap[0x9B] = OCEAN_EVENT_DUTY2;
			EventMap[0x9C] = OCEAN_EVENT_DUTY3;
			EventMap[0x9D] = OCEAN_EVENT_DUTY4;
			EventMap[0x9E] = OCEAN_EVENT_OLD_MODE;
			EventMap[0x9F] = OCEAN_EVENT_TEMPO;
			EventMap[0xA0] = OCEAN_EVENT_HOLD_ON;
			break;
		case OCEAN_VER_BB:
			OCEAN_STATUS_NOTE_MIN = 0x00;
			OCEAN_STATUS_NOTE_MAX = 0xBF;
			OCEAN_STATUS_SEQ_MIN = 0x00;
			OCEAN_STATUS_SEQ_MAX = 0xBF;
			EventMap[0xC0] = OCEAN_EVENT_LOOP;
			EventMap[0xC2] = OCEAN_EVENT_TRANSPOSE;
			EventMap[0xC4] = OCEAN_EVENT_JUMP;
			EventMap[0xC6] = OCEAN_EVENT_STOP;
			EventMap[0xC8] = OCEAN_EVENT_STOP_ALL;
			EventMap[0xCA] = OCEAN_EVENT_AUTO_LEN_ON;
			EventMap[0xCC] = OCEAN_EVENT_AUTO_LEN_OFF;
			EventMap[0xCE] = OCEAN_EVENT_TIE;
			EventMap[0xD0] = OCEAN_EVENT_REST;
			EventMap[0xD2] = OCEAN_EVENT_GLIDE_ON;
			EventMap[0xD4] = OCEAN_EVENT_GLIDE_OFF;
			EventMap[0xD6] = OCEAN_EVENT_EFFECT_ON;
			EventMap[0xD8] = OCEAN_EVENT_EFFECT_OFF;
			EventMap[0xDA] = OCEAN_EVENT_VIBRATO_ON;
			EventMap[0xDC] = OCEAN_EVENT_VIBRATO_OFF;
			EventMap[0xDE] = OCEAN_EVENT_ARP_ON;
			EventMap[0xE0] = OCEAN_EVENT_ARP_OFF;
			EventMap[0xE2] = OCEAN_EVENT_ENV;
			EventMap[0xE4] = OCEAN_EVENT_DRUM;
			EventMap[0xE6] = OCEAN_EVENT_POKE;
			EventMap[0xE8] = OCEAN_EVENT_WAVEFORM;
			EventMap[0xEA] = OCEAN_EVENT_TEMP_WAVEFORM;
			EventMap[0xEC] = OCEAN_EVENT_OLD_WAVEFORM;
			EventMap[0xEE] = OCEAN_EVENT_DUTY;
			EventMap[0xF0] = OCEAN_EVENT_SWEEP;
			EventMap[0xF2] = OCEAN_EVENT_HWREGS;
			break;
		}

		for (curTrack = 0; curTrack < trackCnt; curTrack++)
		{
			midPosM[curTrack] = 0;
			curDelays[curTrack] = 0;
			masterDelays[curTrack] = 0;
			firstNotes[curTrack] = 1;
			holdNotes[curTrack] = 0;
			curVols[curTrack] = 120;
			curEnvs[curTrack] = -1;
			inSeq[curTrack] = 0;
			seqTimes[curTrack] = 0;
			autoLens[curTrack] = 0;
			autoLenAmts[curTrack] = 5;
			/*Write MIDI chunk header with "MTrk"*/
			WriteBE32(&multiMidData[curTrack][midPosM[curTrack]], 0x4D54726B);
			midPosM[curTrack] += 8;
			midTrackBase = midPosM[curTrack];

			curNotes[curTrack] = 0;
			curNoteLens[curTrack] = 0;
			curInsts[curTrack] = 0;
			tracksEnd[curTrack] = 0;
			transposes[curTrack] = 0;
			transpose = 0;
			pitchBend[curTrack] = 0;
			tempoMarker = 0;

			if (drvVers == OCEAN_VER_JP1)
			{
				autoLens[curTrack] = 1;
			}

			/*Add track header*/
			valSize = WriteDeltaTime(multiMidData[curTrack], midPosM[curTrack], 0);
			midPosM[curTrack] += valSize;
			WriteBE16(&multiMidData[curTrack][midPosM[curTrack]], 0xFF03);
			midPosM[curTrack] += 2;
			Write8B(&multiMidData[curTrack][midPosM[curTrack]], strlen(TRK_NAMES[curTrack]));
			midPosM[curTrack]++;
			sprintf((char*)&multiMidData[curTrack][midPosM[curTrack]], TRK_NAMES[curTrack]);
			midPosM[curTrack] += strlen(TRK_NAMES[curTrack]);

			/*Calculate MIDI channel size*/
			trackSizes[curTrack] = midPosM[curTrack] - midTrackBase;
			WriteBE16(&multiMidData[curTrack][midTrackBase - 2], trackSizes[curTrack]);
		}


		ctrlDelay = 0;
		seqTime = 0;
		noteMode = 0;

		for (curTrack = 0; curTrack < 4; curTrack++)
		{
			patPosM[curTrack] = seqPtrs[curTrack];

			/*Workaround for "silent" channel value in Parasol Stars*/
			if (drvVers == OCEAN_VER_PS && patPosM[curTrack] == 0x6913)
			{
				tracksEnd[curTrack] = 1;
			}
		}

		while (songEnd == 0)
		{
			for (curTrack = 0; curTrack < trackCnt; curTrack++)
			{
				if (tracksEnd[0] == 1 && tracksEnd[1] == 1 && tracksEnd[2] == 1 && tracksEnd[3] == 1)
				{
					songEnd = 1;
				}
				while (seqTime >= masterDelays[curTrack] && tracksEnd[curTrack] == 0)
				{
					if (inSeq[curTrack] == 0)
					{
						command[0] = romData[patPosM[curTrack]];
						command[1] = romData[patPosM[curTrack] + 1];
						command[2] = romData[patPosM[curTrack] + 2];
					}
					else
					{
						command[0] = romData[seqPosM[curTrack]];
						command[1] = romData[seqPosM[curTrack] + 1];
						command[2] = romData[seqPosM[curTrack] + 2];
					}

					if (command[0] == OCEAN_STATUS_NOISE && inSeq[curTrack] == 1 && drvVers == OCEAN_VER_JP2)
					{
						if (holdNotes[curTrack] == 1)
						{
							tempPos = WriteNoteEventAltOff(multiMidData[curTrack], midPosM[curTrack], curNotes[curTrack], curNoteLens[curTrack], curDelays[curTrack], firstNotes[curTrack], curTrack, curInsts[curTrack]);
							holdNotes[curTrack] = 0;
							curDelays[curTrack] = 0;
							midPosM[curTrack] = tempPos;
						}
						if (pitchBend[curTrack] == 1)
						{
							tempPos = WriteDeltaTime(multiMidData[curTrack], midPosM[curTrack], 0);
							midPosM[curTrack] += tempPos;
							Write8B(&multiMidData[midPosM[curTrack]], (0xE0 | curTrack));
							Write8B(&multiMidData[midPosM[curTrack] + 1], 0);
							Write8B(&multiMidData[midPosM[curTrack] + 2], 0x40);
							Write8B(&multiMidData[midPosM[curTrack] + 3], 0);
							midPosM[curTrack] += 3;
							pitchBend[curTrack] = 0;
							firstNotes[curTrack] = 1;
						}
						curNotes[curTrack] = command[0] + 24;
						if (curTrack != 2)
						{
							curNotes[curTrack] += 12;
						}
						seqPosM[curTrack]++;
						if (autoLens[curTrack] != 1)
						{
							curNoteLens[curTrack] = command[1] * 5;
							seqPosM[curTrack]++;
						}
						else
						{
							curNoteLens[curTrack] = autoLenAmts[curTrack];
						}
						if (drvVers == OCEAN_VER_JP2 && noteMode == 0)
						{
							curNoteLens[curTrack] *= 6;
						}
						curNoteLens[curTrack] += longLens[curTrack];
						longLens[curTrack] = 0;
						curVol = OceanEnvVel(curTrack, curEnvs[curTrack], curVols[curTrack], curNoteLens[curTrack], tempo);
						tempPos = WriteNoteEventAltOn(multiMidData[curTrack], midPosM[curTrack], curNotes[curTrack], curNoteLens[curTrack], curDelays[curTrack], firstNotes[curTrack], curTrack, curInsts[curTrack]);
						firstNotes[curTrack] = 0;
						holdNotes[curTrack] = 1;
						midPosM[curTrack] = tempPos;
						curDelays[curTrack] = curNoteLens[curTrack];
						masterDelays[curTrack] += curNoteLens[curTrack];
					}

					else if (command[0] >= OCEAN_STATUS_NOTE_MIN && command[0] <= OCEAN_STATUS_NOTE_MAX && inSeq[curTrack] == 1)
					{
						if (holdNotes[curTrack] == 1)
						{
							tempPos = WriteNoteEventAltOff(multiMidData[curTrack], midPosM[curTrack], curNotes[curTrack], curNoteLens[curTrack], curDelays[curTrack], firstNotes[curTrack], curTrack, curInsts[curTrack]);
							holdNotes[curTrack] = 0;
							curDelays[curTrack] = 0;
							midPosM[curTrack] = tempPos;
						}
						if (pitchBend[curTrack] == 1)
						{
							tempPos = WriteDeltaTime(multiMidData[curTrack], midPosM[curTrack], 0);
							midPosM[curTrack] += tempPos;
							Write8B(&multiMidData[curTrack][midPosM[curTrack]], (0xE0 | curTrack));
							Write8B(&multiMidData[curTrack][midPosM[curTrack] + 1], 0);
							Write8B(&multiMidData[curTrack][midPosM[curTrack] + 2], 0x40);
							Write8B(&multiMidData[curTrack][midPosM[curTrack] + 3], 0);
							midPosM[curTrack] += 3;
							pitchBend[curTrack] = 0;
							firstNotes[curTrack] = 1;
						}
						curNotes[curTrack] = command[0] + 24;
						if (curTrack != 2)
						{
							curNotes[curTrack] += 12;
						}
						if (curTrack != 3)
						{
							curNotes[curTrack] += transposes[curTrack];
							curNotes[curTrack] += transpose;
						}

						if (noteMode == 0 && drvVers == OCEAN_VER_JP2 && command[1] >= OCEAN_STATUS_NOTE_LEN_MIN && command[1] <= OCEAN_STATUS_NOTE_LEN_MAX)
						{
							autoLens[curTrack] = 1;
							autoLenAmts[curTrack] = (command[1] - OCEAN_STATUS_NOTE_LEN_MIN) * 5;
							curNoteLens[curTrack] = autoLenAmts[curTrack];
							seqPosM[curTrack] += 2;
						}
						else
						{
							seqPosM[curTrack]++;
							if (autoLens[curTrack] != 1)
							{
								curNoteLens[curTrack] = command[1] * 5;
								seqPosM[curTrack]++;
							}
							else
							{
								curNoteLens[curTrack] = autoLenAmts[curTrack];
							}
							if (curNoteLens[curTrack] == 0)
							{
								curNoteLens[curTrack] = 256 * 5;
							}
						}

						if (drvVers == OCEAN_VER_JP2 && noteMode == 0)
						{
							curNoteLens[curTrack] *= 6;
						}
						curNoteLens[curTrack] += longLens[curTrack];
						longLens[curTrack] = 0;

						curVol = OceanEnvVel(curTrack, curEnvs[curTrack], curVols[curTrack], curNoteLens[curTrack], tempo);
						tempPos = WriteNoteEventAltOn(multiMidData[curTrack], midPosM[curTrack], curNotes[curTrack], curNoteLens[curTrack], curDelays[curTrack], firstNotes[curTrack], curTrack, curInsts[curTrack]);
						firstNotes[curTrack] = 0;
						holdNotes[curTrack] = 1;
						midPosM[curTrack] = tempPos;
						curDelays[curTrack] = curNoteLens[curTrack];
						masterDelays[curTrack] += curNoteLens[curTrack];
					}

					else if (command[0] >= OCEAN_STATUS_SEQ_MIN && command[0] <= OCEAN_STATUS_SEQ_MAX && inSeq[curTrack] != 1)
					{
						if (drvVers != OCEAN_VER_POND)
						{
							seqStart[curTrack] = ReadLE16(&romData[seqOffset + (command[0] * 2)]);
						}
						else
						{
							if (songNum == 7 || songNum == 8)
							{
								seqStart[curTrack] = ReadLE16(&romData[seqOffset + ((command[0] + 11 + 118) * 2)]);
							}
							else
							{
								seqStart[curTrack] = ReadLE16(&romData[seqOffset + ((command[0] + 11) * 2)]);
							}

						}
						seqPosM[curTrack] = seqStart[curTrack];
						inSeq[curTrack] = 1;
						patPosM[curTrack]++;
					}

					else if (command[0] >= OCEAN_STATUS_NOTE_LEN_MIN && command[0] <= OCEAN_STATUS_NOTE_LEN_MAX && (drvVers == OCEAN_VER_JP1 || drvVers == OCEAN_VER_JP2))
					{
						autoLens[curTrack] = 1;
						autoLenAmts[curTrack] = (command[0] - OCEAN_STATUS_NOTE_LEN_MIN) * 5;
						seqPosM[curTrack]++;
					}

					else if (EventMap[command[0]] == OCEAN_EVENT_UNKNOWN0)
					{
						if (inSeq[curTrack] != 1)
						{
							patPosM[curTrack]++;
						}
						else
						{
							seqPosM[curTrack]++;
						}

					}

					else if (EventMap[command[0]] == OCEAN_EVENT_LOOP)
					{
						seqTimes[curTrack] = command[1];
						/*Workaround for The Little Mermaid 2 "loop"*/
						if (command[1] == 0xFF && drvVers == OCEAN_VER_BB && (bnk == 2 || bnk == 3))
						{
							seqTimes[curTrack] = 1;
						}

						if (inSeq[curTrack] != 1)
						{
							patPosM[curTrack] += 2;
						}
						else
						{
							seqPosM[curTrack] += 2;
						}
					}

					else if (EventMap[command[0]] == OCEAN_EVENT_TRANSPOSE)
					{
						transposes[curTrack] = (signed char)command[1];
						if (inSeq[curTrack] != 1)
						{
							patPosM[curTrack] += 2;
						}
						else
						{
							seqPosM[curTrack] += 2;
						}
					}

					else if (EventMap[command[0]] == OCEAN_EVENT_JUMP)
					{
						tracksEnd[curTrack] = 1;
					}

					else if (EventMap[command[0]] == OCEAN_EVENT_STOP)
					{
						if (curTrack == 2)
						{
							curTrack = 2;
						}
						if (inSeq[curTrack] != 1)
						{
							tracksEnd[curTrack] = 1;
						}
						else
						{
							if (seqTimes[curTrack] > 1)
							{
								seqPosM[curTrack] = seqStart[curTrack];
								seqTimes[curTrack]--;
							}
							else
							{
								seqTimes[curTrack] = 1;
								inSeq[curTrack] = 0;
								transposes[curTrack] = 0;
							}

						}
					}

					else if (EventMap[command[0]] == OCEAN_EVENT_GLOBAL_TRANSPOSE && (drvVers == OCEAN_VER_JP1 || drvVers == OCEAN_VER_JP2))
					{
						if (inSeq[curTrack] == 0)
						{
							transpose = (signed char)command[1];
							patPosM[curTrack] += 2;
						}
						/*Same as volume command*/
						else
						{
							seqPosM[curTrack] += 2;
						}
					}

					else if (inSeq == 0)
					{
						tracksEnd[curTrack] = 1;
					}

					else if (EventMap[command[0]] == OCEAN_EVENT_AUTO_LEN_ON)
					{
						autoLens[curTrack] = 1;
						autoLenAmts[curTrack] = command[1] * 5;
						seqPosM[curTrack] += 2;
					}

					else if (EventMap[command[0]] == OCEAN_EVENT_AUTO_LEN_OFF)
					{
						autoLens[curTrack] = 0;
						seqPosM[curTrack]++;
					}

					else if (EventMap[command[0]] == OCEAN_EVENT_TIE)
					{
						curDelays[curTrack] += (256 * 5);
						masterDelays[curTrack] += (256 * 5);
						seqPosM[curTrack]++;
					}

					else if (EventMap[command[0]] == OCEAN_EVENT_REST)
					{
						if (holdNotes[curTrack] == 1)
						{
							tempPos = WriteNoteEventAltOff(multiMidData[curTrack], midPosM[curTrack], curNotes[curTrack], curNoteLens[curTrack], curDelays[curTrack], firstNotes[curTrack], curTrack, curInsts[curTrack]);
							holdNotes[curTrack] = 0;
							curDelays[curTrack] = 0;
							midPosM[curTrack] = tempPos;
						}
						if (noteMode == 0 && drvVers == OCEAN_VER_JP2 && command[1] >= OCEAN_STATUS_NOTE_LEN_MIN && command[1] <= OCEAN_STATUS_NOTE_LEN_MAX)
						{
							autoLens[curTrack] = 1;
							autoLenAmts[curTrack] = (command[1] - OCEAN_STATUS_NOTE_LEN_MIN) * 5;
							curNoteLens[curTrack] = autoLenAmts[curTrack];
							seqPosM[curTrack] += 2;
						}
						else
						{
							if (autoLens[curTrack] != 1)
							{
								curNoteLens[curTrack] = command[1] * 5;
								seqPosM[curTrack] += 2;
							}
							else
							{
								curNoteLens[curTrack] = autoLenAmts[curTrack];
								seqPosM[curTrack]++;
							}
						}
						if (drvVers == OCEAN_VER_JP2 && noteMode == 0)
						{
							curNoteLens[curTrack] *= 6;
						}
						curNoteLens[curTrack] += longLens[curTrack];
						longLens[curTrack] = 0;
						curDelays[curTrack] += curNoteLens[curTrack];
						masterDelays[curTrack] += curNoteLens[curTrack];
					}

					else if (EventMap[command[0]] == OCEAN_EVENT_GLIDE_ON)
					{
						pitchBend[curTrack] = 1;
						seqPosM[curTrack] += 3;
					}

					else if (EventMap[command[0]] == OCEAN_EVENT_GLIDE_OFF)
					{
						seqPosM[curTrack]++;
					}

					else if (EventMap[command[0]] == OCEAN_EVENT_EFFECT_ON)
					{
						pitchBend[curTrack] = 1;
						seqPosM[curTrack] += 3;
					}

					else if (EventMap[command[0]] == OCEAN_EVENT_EFFECT_OFF)
					{
						seqPosM[curTrack]++;
					}

					else if (EventMap[command[0]] == OCEAN_EVENT_VIBRATO_ON)
					{
						seqPosM[curTrack] += 4;
					}

					else if (EventMap[command[0]] == OCEAN_EVENT_VIBRATO_OFF)
					{
						seqPosM[curTrack]++;
					}

					else if (EventMap[command[0]] == OCEAN_EVENT_ARP_ON)
					{
						seqPosM[curTrack] += 2;
					}

					else if (EventMap[command[0]] == OCEAN_EVENT_ARP_OFF)
					{
						seqPosM[curTrack]++;
					}

					else if (EventMap[command[0]] == OCEAN_EVENT_ENV)
					{
						/*Keep the raw NRx2/NR32 value: the velocity is worked out per note*/
						curEnvs[curTrack] = command[1];
						if (curTrack != 2)
						{
							if ((command[1] & 0x08) == 0)
							{
								curVols[curTrack] = ((command[1] & 0xF0) >> 4) * 8;

								if (curVols[curTrack] == 0)
								{
									curVols[curTrack] = 1;
								}
								if (curVols[curTrack] > 120)
								{
									curVols[curTrack] = 120;
								}
							}
							else
							{
								curVols[curTrack] = 120;
							}
						}
						else
						{
							switch (command[1])
							{
							case 0x01:
								curVols[curTrack] = 120;
								break;
							case 0x02:
								curVols[curTrack] = 60;
								break;
							case 0x03:
								curVols[curTrack] = 30;
								break;
							case 0x00:
								curVols[curTrack] = 1;
								break;
							default:
								curVols[curTrack] = 120;
								break;
							}
						}

						seqPosM[curTrack] += 2;
					}

					else if (EventMap[command[0]] == OCEAN_EVENT_DRUM)
					{
						if (holdNotes[curTrack] == 1)
						{
							tempPos = WriteNoteEventAltOff(multiMidData[curTrack], midPosM[curTrack], curNotes[curTrack], curNoteLens[curTrack], curDelays[curTrack], firstNotes[curTrack], curTrack, curInsts[curTrack]);
							holdNotes[curTrack] = 0;
							curDelays[curTrack] = 0;
							midPosM[curTrack] = tempPos;
						}
						if (pitchBend[curTrack] == 1)
						{
							tempPos = WriteDeltaTime(multiMidData[curTrack], midPosM[curTrack], 0);
							midPosM[curTrack] += tempPos;
							Write8B(&multiMidData[curTrack][midPosM[curTrack]], (0xE0 | curTrack));
							Write8B(&multiMidData[curTrack][midPosM[curTrack] + 1], 0);
							Write8B(&multiMidData[curTrack][midPosM[curTrack] + 2], 0x40);
							Write8B(&multiMidData[curTrack][midPosM[curTrack] + 3], 0);
							midPosM[curTrack] += 3;
							pitchBend[curTrack] = 0;
							firstNotes[curTrack] = 1;
						}
						curNotes[curTrack] = command[1] + 24;
						if (curTrack != 2)
						{
							curNotes[curTrack] += 12;
						}
						seqPosM[curTrack] += 2;
						if (autoLens[curTrack] != 1)
						{
							curNoteLens[curTrack] = command[2] * 5;
							seqPosM[curTrack]++;
						}
						else
						{
							curNoteLens[curTrack] = autoLenAmts[curTrack];
						}
						if (drvVers == OCEAN_VER_JP2 && noteMode == 0)
						{
							curNoteLens[curTrack] *= 6;
						}
						curNoteLens[curTrack] += longLens[curTrack];
						longLens[curTrack] = 0;
						curVol = curVols[curTrack];
						tempPos = WriteNoteEventAltOn(multiMidData[curTrack], midPosM[curTrack], curNotes[curTrack], curNoteLens[curTrack], curDelays[curTrack], firstNotes[curTrack], curTrack, curInsts[curTrack]);
						firstNotes[curTrack] = 0;
						holdNotes[curTrack] = 1;
						midPosM[curTrack] = tempPos;
						curDelays[curTrack] = curNoteLens[curTrack];
						masterDelays[curTrack] += curNoteLens[curTrack];
					}

					else if (EventMap[command[0]] == OCEAN_EVENT_POKE)
					{
						seqPosM[curTrack] += 3;
					}

					else if (EventMap[command[0]] == OCEAN_EVENT_WAVEFORM)
					{
						seqPosM[curTrack] += 17;
					}

					else if (EventMap[command[0]] == OCEAN_EVENT_TEMP_WAVEFORM)
					{
						seqPosM[curTrack] += 17;
					}

					else if (EventMap[command[0]] == OCEAN_EVENT_OLD_WAVEFORM)
					{
						seqPosM[curTrack]++;
					}

					else if (EventMap[command[0]] == OCEAN_EVENT_DUTY)
					{
						seqPosM[curTrack] += 2;
					}

					else if (EventMap[command[0]] == OCEAN_EVENT_SWEEP)
					{
						seqPosM[curTrack] += 5;
						if (autoLens != 1)
						{
							curDelays[curTrack] += (romData[seqPosM[curTrack]] * 5);
							masterDelays[curTrack] += (romData[seqPosM[curTrack]] * 5);
							seqPosM[curTrack]++;
						}
					}

					else if (EventMap[command[0]] == OCEAN_EVENT_ENV_SEQ)
					{
						seqPosM[curTrack] += 2;
					}

					else if (EventMap[command[0]] == OCEAN_EVENT_LONG)
					{
						/*LONG doesn't wait: it sets the length counter to 32n + 256 and reading goes on,
						so the extra time is only added to the NEXT note/rest/drum (in the data, END always follows)*/
						longLens[curTrack] = (32 * command[1] + 256) * 5;
						if (noteMode == 0)
						{
							longLens[curTrack] *= 6;
						}
						seqPosM[curTrack] += 2;
					}

					else if (EventMap[command[0]] == OCEAN_EVENT_ENV_HOLD)
					{
						seqPosM[curTrack] += 2;
					}

					else if (EventMap[command[0]] == OCEAN_EVENT_DUTY1)
					{
						seqPosM[curTrack]++;
					}

					else if (EventMap[command[0]] == OCEAN_EVENT_DUTY2)
					{
						seqPosM[curTrack]++;
					}

					else if (EventMap[command[0]] == OCEAN_EVENT_DUTY3)
					{
						seqPosM[curTrack]++;
					}

					else if (EventMap[command[0]] == OCEAN_EVENT_DUTY4)
					{
						seqPosM[curTrack]++;
					}

					else if (EventMap[command[0]] == OCEAN_EVENT_OLD_MODE)
					{
						noteMode = 1;
						if (tempoMarker < 1)
						{
							if (songTempo <= 1)
							{
								tempo = 80;
							}
							else
							{
								tempo = (60 - (songTempo + 1)) * 1.9;
							}
							ctrlMidPos++;
							valSize = WriteDeltaTime(ctrlMidData, ctrlMidPos, ctrlDelay);
							ctrlDelay = 0;
							ctrlMidPos += valSize;
							WriteBE24(&ctrlMidData[ctrlMidPos], 0xFF5103);
							ctrlMidPos += 3;
							WriteBE24(&ctrlMidData[ctrlMidPos], 60000000 / tempo);
							ctrlMidPos += 2;
							tempoMarker++;
						}

						else if (EventMap[command[0]] == OCEAN_EVENT_STOP_ALL && drvVers == OCEAN_VER_BB)
						{
							for (j = 0; j < 4; j++)
							{
								tracksEnd[j] = 1;
							}
						}

						else if (EventMap[command[0]] == OCEAN_EVENT_HWREGS)
						{
							seqPosM[curTrack] += 4;
							if (autoLens[curTrack] == 1)
							{
								seqPosM[curTrack]++;
							}
						}

						seqPosM[curTrack]++;
					}

					/*Unknown command*/
					else
					{
						seqPosM[curTrack]++;
					}
				}
			}
			seqTime += 5;
			ctrlDelay += 5;

		}

		for (curTrack = 0; curTrack < trackCnt; curTrack++)
		{
			if (holdNotes[curTrack] == 1)
			{
				tempPos = WriteNoteEventAltOff(multiMidData[curTrack], midPosM[curTrack], curNotes[curTrack], curNoteLens[curTrack], curDelays[curTrack], firstNotes[curTrack], curTrack, curInsts[curTrack]);
				holdNotes[curTrack] = 0;
				curDelays[curTrack] = 0;
				midPosM[curTrack] = tempPos;
			}
			/*End of track*/
			WriteBE32(&multiMidData[curTrack][midPosM[curTrack]], 0xFF2F00);
			midPosM[curTrack] += 4;
			firstNotes[curTrack] = 0;

			/*Calculate MIDI channel size*/
			trackSizes[curTrack] = midPosM[curTrack] - midTrackBase;
			WriteBE16(&multiMidData[curTrack][midTrackBase - 2], trackSizes[curTrack]);
		}

		/*End of control track*/
		ctrlMidPos++;
		WriteBE32(&ctrlMidData[ctrlMidPos], 0xFF2F00);
		ctrlMidPos += 4;

		/*Calculate MIDI channel size*/
		ctrlTrackSize = ctrlMidPos - ctrlMidTrackBase;
		WriteBE16(&ctrlMidData[ctrlMidTrackBase - 2], ctrlTrackSize);

		sprintf(outfile, "song%d.mid", songNum);
		fwrite(ctrlMidData, ctrlMidPos, 1, mid);

		for (curTrack = 0; curTrack < 4; curTrack++)
		{
			fwrite(multiMidData[curTrack], midPosM[curTrack], 1, mid);
			free(multiMidData[curTrack]);
		}
		free(ctrlMidData);
		fclose(mid);
	}
}

/*Convert the song data to MIDI - Mr. Nutz*/
void OcnNutzSong2mid()
{
	static const char* TRK_NAMES[4] = { "Square 1", "Square 2", "Wave", "Noise" };
	unsigned char command[4];
	int curTrack = 0;
	int curNote = 0;
	int tempNote = 0;
	unsigned int curNotes[4];
	int curNoteLen = 0;
	int curNoteLens[4];
	int curDelay = 0;
	int curDelays[4];
	int ctrlDelay = 0;
	int masterDelay = 0;
	int masterDelays[4];
	int autoLens[4] = { 0, 0, 0, 0 };
	int autoLenAmts[4] = { 1, 1, 1, 1 };
	int seqEnd = 0;
	int tracksEnd[4] = { 0, 0, 0, 0 };
	int songEnd = 0;
	unsigned int seqPos = 0;
	unsigned int seqPosM[4];
	unsigned int patPos;
	unsigned int patPosM[4];
	unsigned int noteLensPtr;
	unsigned int romPos = 0;
	unsigned int midPos = 0;
	unsigned int midPosM[4];
	long ctrlMidPos = 0;
	long midTrackBase = 0;
	long ctrlMidTrackBase = 0;
	long tempPos = 0;
	int valSize = 0;
	long trackSize = 0;
	long trackSizes[4];
	long ctrlTrackSize = 0;
	int initTempo = 0;
	int tempo = 150;
	long jumpPos = 0;
	long jumpPosEnd = 0;
	int curVols[4];
	int curEnvs[4];
	int holdNote = 0;
	int holdNotes[4];
	int transpose = 0;
	int transposes[4];
	int trackCnt = 4;
	int ticks = 120;
	int k = 0;
	int firstNote = 0;
	int firstNotes[4];
	long seqTime = 0;
	int curInsts[4];
	int prevNotes[4];
	int tie;
	int seqStart[4];
	int inSeq[4] = { 0, 0, 0, 0 };
	int seqTimes[4] = { 0, 0, 0, 0 };
	int pitchBend[4] = { 0, 0, 0, 0 };
	int noteMode;
	int tempoMarker;
	long patPtr;
	unsigned char lowNibble = 0;
	unsigned char highNibble = 0;
	int longLens[4] = { 0, 0, 0, 0 };
	long partStart = 0;
	long ctrlTime = 0;
	long ctrlGap = 0;

	for (curTrack = 0; curTrack < trackCnt; curTrack++)
	{
		midPosM[curTrack] = 0;
	}

	if (multiBanks != 0)
	{
		snprintf(folderName, sizeof(folderName), "Bank %i", (curBank + 1));
		_mkdir(folderName);
	}

	midLength = 0x10000;

	ctrlMidData = (unsigned char*)malloc(midLength);

	for (j = 0; j < trackCnt; j++)
	{
		multiMidData[j] = (unsigned char*)malloc(midLength);
	}

	ctrlMidData = (unsigned char*)malloc(midLength);

	for (j = 0; j < midLength; j++)
	{
		for (k = 0; k < trackCnt; k++)
		{
			multiMidData[k][j] = 0;
		}

		ctrlMidData[j] = 0;
	}

	for (j = 0; j < midLength; j++)
	{
		for (k = 0; k < trackCnt; k++)
		{
			multiMidData[k][j] = 0;
		}

		ctrlMidData[j] = 0;
	}

	if (multiBanks == 0)
	{
		sprintf(outfile, "song%d.mid", songNum);
	}
	else
	{
		sprintf(outfile, "Bank %i/song%d.mid", (curBank + 1), songNum);
	}
	if ((mid = fopen(outfile, "wb")) == NULL)
	{
		printf("ERROR: Unable to write to file song%i.mid!\n", songNum);
		exit(2);
	}
	else
	{
		/*Write MIDI header with "MThd"*/
		WriteBE32(&ctrlMidData[ctrlMidPos], 0x4D546864);
		WriteBE32(&ctrlMidData[ctrlMidPos + 4], 0x00000006);
		ctrlMidPos += 8;

		WriteBE16(&ctrlMidData[ctrlMidPos], 0x0001);
		WriteBE16(&ctrlMidData[ctrlMidPos + 2], trackCnt + 1);
		WriteBE16(&ctrlMidData[ctrlMidPos + 4], ticks);
		ctrlMidPos += 6;

		/*Write initial MIDI information for "control" track*/
		WriteBE32(&ctrlMidData[ctrlMidPos], 0x4D54726B);
		ctrlMidPos += 8;
		ctrlMidTrackBase = ctrlMidPos;

		/*Set channel name (blank)*/
		WriteDeltaTime(ctrlMidData, ctrlMidPos, 0);
		ctrlMidPos++;
		WriteBE16(&ctrlMidData[ctrlMidPos], 0xFF03);
		Write8B(&ctrlMidData[ctrlMidPos + 2], 0);
		ctrlMidPos += 2;

		/*Set initial tempo*/

		if (drvVers == OCEAN_VER_JP1)
		{
			if (songTempo <= 1)
			{
				tempo = 80;
			}
			else
			{
				tempo = (60 - (songTempo + 1)) * 1.9;
			}
		}
		else if (drvVers == OCEAN_VER_JP2 || drvVers == OCEAN_VER_NUTZ)
		{
			/*Mr. Nutz uses Jurassic Park 2's normal tempo mode*/
			tempo = 0xFFFF / (songTempo + 1) / 80;
		}
		WriteDeltaTime(ctrlMidData, ctrlMidPos, 0);
		ctrlMidPos++;
		WriteBE32(&ctrlMidData[ctrlMidPos], 0xFF5103);
		ctrlMidPos += 4;

		WriteBE24(&ctrlMidData[ctrlMidPos], 60000000 / tempo);
		ctrlMidPos += 3;

		/*Set time signature*/
		WriteDeltaTime(ctrlMidData, ctrlMidPos, 0);
		ctrlMidPos++;
		WriteBE24(&ctrlMidData[ctrlMidPos], 0xFF5804);
		ctrlMidPos += 3;
		WriteBE32(&ctrlMidData[ctrlMidPos], 0x04021808);
		ctrlMidPos += 4;

		/*Set key signature*/
		WriteDeltaTime(ctrlMidData, ctrlMidPos, 0);
		ctrlMidPos++;
		WriteBE24(&ctrlMidData[ctrlMidPos], 0xFF5902);
		ctrlMidPos += 4;

		switch (drvVers)
		{
		case OCEAN_VER_NUTZ:
			/*Fall-through*/
		default:
			OCEAN_STATUS_NOTE_MIN = 0x00;
			OCEAN_STATUS_NOTE_MAX = 0x80;
			OCEAN_STATUS_NOTE_LEN_MIN = 0xBF;
			OCEAN_STATUS_NOTE_LEN_MAX = 0xFF;
			OCEAN_STATUS_NOISE = 0x60;
			EventMap[0x80] = OCEAN_EVENT_TRANSPOSE;
			EventMap[0x81] = OCEAN_EVENT_JUMP;
			EventMap[0x82] = OCEAN_EVENT_STOP;
			EventMap[0x83] = OCEAN_EVENT_AUTO_LEN_ON;
			EventMap[0x84] = OCEAN_EVENT_AUTO_LEN_OFF;
			EventMap[0x85] = OCEAN_EVENT_LONG;
			EventMap[0x86] = OCEAN_EVENT_REST;
			EventMap[0x87] = OCEAN_EVENT_GLIDE_ON;
			EventMap[0x88] = OCEAN_EVENT_GLIDE_OFF;
			EventMap[0x89] = OCEAN_EVENT_EFFECT_ON;
			EventMap[0x8A] = OCEAN_EVENT_EFFECT_OFF;
			EventMap[0x8B] = OCEAN_EVENT_VIBRATO_ON;
			EventMap[0x8C] = OCEAN_EVENT_VIBRATO_OFF;
			EventMap[0x8D] = OCEAN_EVENT_ARP_ON;
			EventMap[0x8E] = OCEAN_EVENT_ARP_OFF;
			EventMap[0x8F] = OCEAN_EVENT_ENV;
			EventMap[0x90] = OCEAN_EVENT_DRUM;
			EventMap[0x91] = OCEAN_EVENT_POKE;
			EventMap[0x92] = OCEAN_EVENT_WAVEFORM;
			EventMap[0x93] = OCEAN_EVENT_TEMP_WAVEFORM;
			EventMap[0x94] = OCEAN_EVENT_OLD_WAVEFORM;
			EventMap[0x95] = OCEAN_EVENT_DUTY;
			EventMap[0x96] = OCEAN_EVENT_SWEEP;
			EventMap[0x97] = OCEAN_EVENT_GLOBAL_TRANSPOSE;
			EventMap[0x98] = OCEAN_EVENT_ENV_SEQ;
			EventMap[0x99] = OCEAN_EVENT_ENV_HOLD;
			EventMap[0x9A] = OCEAN_EVENT_DUTY1;
			EventMap[0x9B] = OCEAN_EVENT_DUTY2;
			EventMap[0x9C] = OCEAN_EVENT_DUTY3;
			EventMap[0x9D] = OCEAN_EVENT_DUTY4;
			EventMap[0x9E] = OCEAN_EVENT_OLD_MODE;
			EventMap[0x9F] = OCEAN_EVENT_TEMPO;
			EventMap[0xA0] = OCEAN_EVENT_HOLD_ON;
			break;
		}

		for (curTrack = 0; curTrack < trackCnt; curTrack++)
		{
			midPosM[curTrack] = 0;
			curDelays[curTrack] = 0;
			masterDelays[curTrack] = 0;
			firstNotes[curTrack] = 1;
			holdNotes[curTrack] = 0;
			curVols[curTrack] = 120;
			curEnvs[curTrack] = -1;
			inSeq[curTrack] = 0;
			seqTimes[curTrack] = 0;
			autoLens[curTrack] = 0;
			autoLenAmts[curTrack] = 5;
			/*Write MIDI chunk header with "MTrk"*/
			WriteBE32(&multiMidData[curTrack][midPosM[curTrack]], 0x4D54726B);
			midPosM[curTrack] += 8;
			midTrackBase = midPosM[curTrack];

			curNotes[curTrack] = 0;
			curNoteLens[curTrack] = 0;
			curInsts[curTrack] = 0;
			tracksEnd[curTrack] = 0;
			transposes[curTrack] = 0;
			transpose = 0;
			pitchBend[curTrack] = 0;
			tempoMarker = 0;

			if (drvVers == OCEAN_VER_JP1)
			{
				autoLens[curTrack] = 1;
			}

			/*Add track header*/
			valSize = WriteDeltaTime(multiMidData[curTrack], midPosM[curTrack], 0);
			midPosM[curTrack] += valSize;
			WriteBE16(&multiMidData[curTrack][midPosM[curTrack]], 0xFF03);
			midPosM[curTrack] += 2;
			Write8B(&multiMidData[curTrack][midPosM[curTrack]], strlen(TRK_NAMES[curTrack]));
			midPosM[curTrack]++;
			sprintf((char*)&multiMidData[curTrack][midPosM[curTrack]], TRK_NAMES[curTrack]);
			midPosM[curTrack] += strlen(TRK_NAMES[curTrack]);

			/*Calculate MIDI channel size*/
			trackSizes[curTrack] = midPosM[curTrack] - midTrackBase;
			WriteBE16(&multiMidData[curTrack][midTrackBase - 2], trackSizes[curTrack]);
		}

		patPos = songPtr;
		noteMode = 0;

		while (songEnd == 0)
		{

			/*A 0 word ends the chain (tunes 7 and 9); $FFxx jumps back (treated as the loop point)*/
			if (ReadLE16(&romData[patPos]) != 0x0000 && romData[patPos + 1] != 0xFF)
			{
				patPtr = ReadLE16(&romData[patPos]);

				/*The driver starts the next part only when every channel has ended, so a part lasts as long as its longest channel.
				Pad the channels that ended early up to that point.*/
				partStart = 0;
				for (curTrack = 0; curTrack < trackCnt; curTrack++)
				{
					if (masterDelays[curTrack] > partStart)
					{
						partStart = masterDelays[curTrack];
					}
				}
				for (curTrack = 0; curTrack < trackCnt; curTrack++)
				{
					curDelays[curTrack] += (partStart - masterDelays[curTrack]);
					masterDelays[curTrack] = partStart;
					longLens[curTrack] = 0;
				}
				seqTime = partStart;
				for (curTrack = 0; curTrack < trackCnt; curTrack++)
				{
					seqPtrs[curTrack] = ReadLE16(&romData[patPtr + (curTrack * 2)]);
					if (seqPtrs[curTrack] != 0x0000)
					{
						tracksEnd[curTrack] = 0;
						seqPosM[curTrack] = seqPtrs[curTrack];
					}
					else
					{
						tracksEnd[curTrack] = 1;
					}
				}
				patPos += 2;
				seqEnd = 0;

				while (seqEnd == 0)
				{
					for (curTrack = 0; curTrack < trackCnt; curTrack++)
					{
						if (tracksEnd[0] == 1 && tracksEnd[1] == 1 && tracksEnd[2] == 1 && tracksEnd[3] == 1)
						{
							seqEnd = 1;
						}
						while (seqTime >= masterDelays[curTrack] && tracksEnd[curTrack] == 0)
						{
							command[0] = romData[seqPosM[curTrack]];
							command[1] = romData[seqPosM[curTrack] + 1];
							command[2] = romData[seqPosM[curTrack] + 2];

							if (command[0] == OCEAN_STATUS_NOISE && inSeq[curTrack] == 1 && drvVers == OCEAN_VER_JP2)
							{
								if (holdNotes[curTrack] == 1)
								{
									tempPos = WriteNoteEventAltOff(multiMidData[curTrack], midPosM[curTrack], curNotes[curTrack], curNoteLens[curTrack], curDelays[curTrack], firstNotes[curTrack], curTrack, curInsts[curTrack]);
									holdNotes[curTrack] = 0;
									curDelays[curTrack] = 0;
									midPosM[curTrack] = tempPos;
								}
								if (pitchBend[curTrack] == 1)
								{
									tempPos = WriteDeltaTime(multiMidData[curTrack], midPosM[curTrack], 0);
									midPosM[curTrack] += tempPos;
									Write8B(&multiMidData[midPosM[curTrack]], (0xE0 | curTrack));
									Write8B(&multiMidData[midPosM[curTrack] + 1], 0);
									Write8B(&multiMidData[midPosM[curTrack] + 2], 0x40);
									Write8B(&multiMidData[midPosM[curTrack] + 3], 0);
									midPosM[curTrack] += 3;
									pitchBend[curTrack] = 0;
									firstNotes[curTrack] = 1;
								}
								curNotes[curTrack] = command[0] + 24;
								if (curTrack != 2)
								{
									curNotes[curTrack] += 12;
								}
								seqPosM[curTrack]++;
								if (autoLens[curTrack] != 1)
								{
									curNoteLens[curTrack] = command[1] * 5;
									seqPosM[curTrack]++;
								}
								else
								{
									curNoteLens[curTrack] = autoLenAmts[curTrack];
								}
								if (noteMode == 0)
								{
									curNoteLens[curTrack] *= 6;
								}
								curNoteLens[curTrack] += longLens[curTrack];
								longLens[curTrack] = 0;
								curVol = OceanEnvVel(curTrack, curEnvs[curTrack], curVols[curTrack], curNoteLens[curTrack], tempo);
								tempPos = WriteNoteEventAltOn(multiMidData[curTrack], midPosM[curTrack], curNotes[curTrack], curNoteLens[curTrack], curDelays[curTrack], firstNotes[curTrack], curTrack, curInsts[curTrack]);
								firstNotes[curTrack] = 0;
								holdNotes[curTrack] = 1;
								midPosM[curTrack] = tempPos;
								curDelays[curTrack] = curNoteLens[curTrack];
								masterDelays[curTrack] += curNoteLens[curTrack];
							}

							else if (command[0] >= OCEAN_STATUS_NOTE_MIN && command[0] <= OCEAN_STATUS_NOTE_MAX)
							{
								if (holdNotes[curTrack] == 1)
								{
									tempPos = WriteNoteEventAltOff(multiMidData[curTrack], midPosM[curTrack], curNotes[curTrack], curNoteLens[curTrack], curDelays[curTrack], firstNotes[curTrack], curTrack, curInsts[curTrack]);
									holdNotes[curTrack] = 0;
									curDelays[curTrack] = 0;
									midPosM[curTrack] = tempPos;
								}
								if (pitchBend[curTrack] == 1)
								{
									tempPos = WriteDeltaTime(multiMidData[curTrack], midPosM[curTrack], 0);
									midPosM[curTrack] += tempPos;
									Write8B(&multiMidData[curTrack][midPosM[curTrack]], (0xE0 | curTrack));
									Write8B(&multiMidData[curTrack][midPosM[curTrack] + 1], 0);
									Write8B(&multiMidData[curTrack][midPosM[curTrack] + 2], 0x40);
									Write8B(&multiMidData[curTrack][midPosM[curTrack] + 3], 0);
									midPosM[curTrack] += 3;
									pitchBend[curTrack] = 0;
									firstNotes[curTrack] = 1;
								}
								curNotes[curTrack] = command[0] + 24;
								if (curTrack != 2)
								{
									curNotes[curTrack] += 12;
								}
								if (curTrack != 3)
								{
									curNotes[curTrack] += transposes[curTrack];
									curNotes[curTrack] += transpose;
								}

								if (noteMode == 0 && command[1] >= OCEAN_STATUS_NOTE_LEN_MIN && command[1] <= OCEAN_STATUS_NOTE_LEN_MAX)
								{
									autoLens[curTrack] = 1;
									autoLenAmts[curTrack] = (command[1] - OCEAN_STATUS_NOTE_LEN_MIN) * 5;
									curNoteLens[curTrack] = autoLenAmts[curTrack];
									seqPosM[curTrack] += 2;
								}
								else
								{
									seqPosM[curTrack]++;
									if (autoLens[curTrack] != 1)
									{
										curNoteLens[curTrack] = command[1] * 5;
										seqPosM[curTrack]++;
									}
									else
									{
										curNoteLens[curTrack] = autoLenAmts[curTrack];
									}
									if (curNoteLens[curTrack] == 0)
									{
										curNoteLens[curTrack] = 256 * 5;
									}
								}

								if (noteMode == 0)
								{
									curNoteLens[curTrack] *= 6;
								}
								curNoteLens[curTrack] += longLens[curTrack];
								longLens[curTrack] = 0;

								curVol = OceanEnvVel(curTrack, curEnvs[curTrack], curVols[curTrack], curNoteLens[curTrack], tempo);
								tempPos = WriteNoteEventAltOn(multiMidData[curTrack], midPosM[curTrack], curNotes[curTrack], curNoteLens[curTrack], curDelays[curTrack], firstNotes[curTrack], curTrack, curInsts[curTrack]);
								firstNotes[curTrack] = 0;
								holdNotes[curTrack] = 1;
								midPosM[curTrack] = tempPos;
								curDelays[curTrack] = curNoteLens[curTrack];
								masterDelays[curTrack] += curNoteLens[curTrack];
							}

							else if (command[0] >= OCEAN_STATUS_NOTE_LEN_MIN && command[0] <= OCEAN_STATUS_NOTE_LEN_MAX)
							{
								autoLens[curTrack] = 1;
								autoLenAmts[curTrack] = (command[0] - OCEAN_STATUS_NOTE_LEN_MIN) * 5;
								seqPosM[curTrack]++;
							}

							else if (EventMap[command[0]] == OCEAN_EVENT_LOOP)
							{
								seqTimes[curTrack] = command[1];
								seqPosM[curTrack] += 2;
							}

							else if (EventMap[command[0]] == OCEAN_EVENT_TRANSPOSE)
							{
								transposes[curTrack] = (signed char)command[1];
								seqPosM[curTrack] += 2;
							}

							else if (EventMap[command[0]] == OCEAN_EVENT_JUMP)
							{
								tracksEnd[curTrack] = 1;
							}

							else if (EventMap[command[0]] == OCEAN_EVENT_STOP)
							{
								if (inSeq[curTrack] != 1)
								{
									/*END stops the channel (volume 0), so the note ends here; a pending LONG is dropped*/
									if (holdNotes[curTrack] == 1)
									{
										tempPos = WriteNoteEventAltOff(multiMidData[curTrack], midPosM[curTrack], curNotes[curTrack], curNoteLens[curTrack], curDelays[curTrack], firstNotes[curTrack], curTrack, curInsts[curTrack]);
										holdNotes[curTrack] = 0;
										curDelays[curTrack] = 0;
										midPosM[curTrack] = tempPos;
									}
									longLens[curTrack] = 0;
									tracksEnd[curTrack] = 1;
								}
								else
								{
									if (seqTimes[curTrack] > 1)
									{
										seqPosM[curTrack] = seqStart[curTrack];
										seqTimes[curTrack]--;
									}
									else
									{
										seqTimes[curTrack] = 1;
										inSeq[curTrack] = 0;
										transposes[curTrack] = 0;
									}

								}
							}

							else if (EventMap[command[0]] == OCEAN_EVENT_GLOBAL_TRANSPOSE && (drvVers == OCEAN_VER_JP1 || drvVers == OCEAN_VER_JP2))
							{
								transpose = (signed char)command[1];
								seqPosM[curTrack] += 2;
							}

							else if (EventMap[command[0]] == OCEAN_EVENT_AUTO_LEN_ON)
							{
								autoLens[curTrack] = 1;
								autoLenAmts[curTrack] = command[1] * 5;
								seqPosM[curTrack] += 2;
							}

							else if (EventMap[command[0]] == OCEAN_EVENT_AUTO_LEN_OFF)
							{
								autoLens[curTrack] = 0;
								seqPosM[curTrack]++;
							}

							else if (EventMap[command[0]] == OCEAN_EVENT_TIE)
							{
								curDelays[curTrack] += (256 * 5);
								masterDelays[curTrack] += (256 * 5);
								seqPosM[curTrack]++;
							}

							else if (EventMap[command[0]] == OCEAN_EVENT_REST)
							{
								if (holdNotes[curTrack] == 1)
								{
									tempPos = WriteNoteEventAltOff(multiMidData[curTrack], midPosM[curTrack], curNotes[curTrack], curNoteLens[curTrack], curDelays[curTrack], firstNotes[curTrack], curTrack, curInsts[curTrack]);
									holdNotes[curTrack] = 0;
									curDelays[curTrack] = 0;
									midPosM[curTrack] = tempPos;
								}
								if (noteMode == 0 && command[1] >= OCEAN_STATUS_NOTE_LEN_MIN && command[1] <= OCEAN_STATUS_NOTE_LEN_MAX)
								{
									autoLens[curTrack] = 1;
									autoLenAmts[curTrack] = (command[1] - OCEAN_STATUS_NOTE_LEN_MIN) * 5;
									curNoteLens[curTrack] = autoLenAmts[curTrack];
									seqPosM[curTrack] += 2;
								}
								else
								{
									if (autoLens[curTrack] != 1)
									{
										curNoteLens[curTrack] = command[1] * 5;
										seqPosM[curTrack] += 2;
									}
									else
									{
										curNoteLens[curTrack] = autoLenAmts[curTrack];
										seqPosM[curTrack]++;
									}
								}
								if (noteMode == 0)
								{
									curNoteLens[curTrack] *= 6;
								}
								curNoteLens[curTrack] += longLens[curTrack];
								longLens[curTrack] = 0;
								curDelays[curTrack] += curNoteLens[curTrack];
								masterDelays[curTrack] += curNoteLens[curTrack];
							}

							else if (EventMap[command[0]] == OCEAN_EVENT_GLIDE_ON)
							{
								pitchBend[curTrack] = 1;
								seqPosM[curTrack] += 3;
							}

							else if (EventMap[command[0]] == OCEAN_EVENT_GLIDE_OFF)
							{
								seqPosM[curTrack]++;
							}

							else if (EventMap[command[0]] == OCEAN_EVENT_EFFECT_ON)
							{
								pitchBend[curTrack] = 1;
								seqPosM[curTrack] += 3;
							}

							else if (EventMap[command[0]] == OCEAN_EVENT_EFFECT_OFF)
							{
								seqPosM[curTrack]++;
							}

							else if (EventMap[command[0]] == OCEAN_EVENT_VIBRATO_ON)
							{
								seqPosM[curTrack] += 4;
							}

							else if (EventMap[command[0]] == OCEAN_EVENT_VIBRATO_OFF)
							{
								seqPosM[curTrack]++;
							}

							else if (EventMap[command[0]] == OCEAN_EVENT_ARP_ON)
							{
								seqPosM[curTrack] += 2;
							}

							else if (EventMap[command[0]] == OCEAN_EVENT_ARP_OFF)
							{
								seqPosM[curTrack]++;
							}

							else if (EventMap[command[0]] == OCEAN_EVENT_ENV)
							{
								/*Keep the raw NRx2/NR32 value: the velocity is worked out per note*/
								curEnvs[curTrack] = command[1];
								if (curTrack != 2)
								{
									if ((command[1] & 0x08) == 0)
									{
										curVols[curTrack] = ((command[1] & 0xF0) >> 4) * 8;

										if (curVols[curTrack] == 0)
										{
											curVols[curTrack] = 1;
										}
										if (curVols[curTrack] > 120)
										{
											curVols[curTrack] = 120;
										}
									}
									else
									{
										curVols[curTrack] = 120;
									}
								}
								else
								{
									switch (command[1])
									{
									case 0x01:
										curVols[curTrack] = 120;
										break;
									case 0x02:
										curVols[curTrack] = 60;
										break;
									case 0x03:
										curVols[curTrack] = 30;
										break;
									case 0x00:
										curVols[curTrack] = 1;
										break;
									default:
										curVols[curTrack] = 120;
										break;
									}
								}

								seqPosM[curTrack] += 2;
							}

							else if (EventMap[command[0]] == OCEAN_EVENT_DRUM)
							{
								if (holdNotes[curTrack] == 1)
								{
									tempPos = WriteNoteEventAltOff(multiMidData[curTrack], midPosM[curTrack], curNotes[curTrack], curNoteLens[curTrack], curDelays[curTrack], firstNotes[curTrack], curTrack, curInsts[curTrack]);
									holdNotes[curTrack] = 0;
									curDelays[curTrack] = 0;
									midPosM[curTrack] = tempPos;
								}
								if (pitchBend[curTrack] == 1)
								{
									tempPos = WriteDeltaTime(multiMidData[curTrack], midPosM[curTrack], 0);
									midPosM[curTrack] += tempPos;
									Write8B(&multiMidData[curTrack][midPosM[curTrack]], (0xE0 | curTrack));
									Write8B(&multiMidData[curTrack][midPosM[curTrack] + 1], 0);
									Write8B(&multiMidData[curTrack][midPosM[curTrack] + 2], 0x40);
									Write8B(&multiMidData[curTrack][midPosM[curTrack] + 3], 0);
									midPosM[curTrack] += 3;
									pitchBend[curTrack] = 0;
									firstNotes[curTrack] = 1;
								}
								curNotes[curTrack] = command[1] + 24;
								if (curTrack != 2)
								{
									curNotes[curTrack] += 12;
								}
								seqPosM[curTrack] += 2;
								if (autoLens[curTrack] != 1)
								{
									curNoteLens[curTrack] = command[2] * 5;
									seqPosM[curTrack]++;
								}
								else
								{
									curNoteLens[curTrack] = autoLenAmts[curTrack];
								}
								if (noteMode == 0)
								{
									curNoteLens[curTrack] *= 6;
								}
								curNoteLens[curTrack] += longLens[curTrack];
								longLens[curTrack] = 0;
								curVol = curVols[curTrack];
								tempPos = WriteNoteEventAltOn(multiMidData[curTrack], midPosM[curTrack], curNotes[curTrack], curNoteLens[curTrack], curDelays[curTrack], firstNotes[curTrack], curTrack, curInsts[curTrack]);
								firstNotes[curTrack] = 0;
								holdNotes[curTrack] = 1;
								midPosM[curTrack] = tempPos;
								curDelays[curTrack] = curNoteLens[curTrack];
								masterDelays[curTrack] += curNoteLens[curTrack];
							}

							else if (EventMap[command[0]] == OCEAN_EVENT_POKE)
							{
								seqPosM[curTrack] += 3;
							}

							else if (EventMap[command[0]] == OCEAN_EVENT_WAVEFORM)
							{
								seqPosM[curTrack] += 17;
							}

							else if (EventMap[command[0]] == OCEAN_EVENT_TEMP_WAVEFORM)
							{
								seqPosM[curTrack] += 17;
							}

							else if (EventMap[command[0]] == OCEAN_EVENT_OLD_WAVEFORM)
							{
								seqPosM[curTrack]++;
							}

							else if (EventMap[command[0]] == OCEAN_EVENT_DUTY)
							{
								seqPosM[curTrack] += 2;
							}

							else if (EventMap[command[0]] == OCEAN_EVENT_SWEEP)
							{
								seqPosM[curTrack] += 5;
								if (autoLens != 1)
								{
									curDelays[curTrack] += (romData[seqPosM[curTrack]] * 5);
									masterDelays[curTrack] += (romData[seqPosM[curTrack]] * 5);
									seqPosM[curTrack]++;
								}
							}

							else if (EventMap[command[0]] == OCEAN_EVENT_ENV_SEQ)
							{
								seqPosM[curTrack] += 2;
							}

							else if (EventMap[command[0]] == OCEAN_EVENT_LONG)
							{
								/*LONG doesn't wait: it sets the length counter to 32n + 256 and reading goes on,
								so the extra time is only added to the NEXT note/rest/drum (in the data, END always follows)*/
								longLens[curTrack] = (32 * command[1] + 256) * 5;
								if (noteMode == 0)
								{
									longLens[curTrack] *= 6;
								}
								seqPosM[curTrack] += 2;
							}

							else if (EventMap[command[0]] == OCEAN_EVENT_TEMPO)
							{
								tempo = 0xFFFF / (command[1] + 1) / 80;
								/*Place the tempo change at this channel's current time*/
								ctrlGap = masterDelays[curTrack] - ctrlTime;
								if (ctrlGap < 0)
								{
									ctrlGap = 0;
								}
								ctrlTime += ctrlGap;
								ctrlMidPos++;
								valSize = WriteDeltaTime(ctrlMidData, ctrlMidPos, ctrlGap);
								ctrlMidPos += valSize;
								WriteBE24(&ctrlMidData[ctrlMidPos], 0xFF5103);
								ctrlMidPos += 3;
								WriteBE24(&ctrlMidData[ctrlMidPos], 60000000 / tempo);
								ctrlMidPos += 2;
								seqPosM[curTrack] += 2;
							}

							else if (EventMap[command[0]] == OCEAN_EVENT_ENV_HOLD)
							{
								seqPosM[curTrack] += 2;
							}

							else if (EventMap[command[0]] == OCEAN_EVENT_DUTY1)
							{
								seqPosM[curTrack]++;
							}

							else if (EventMap[command[0]] == OCEAN_EVENT_DUTY2)
							{
								seqPosM[curTrack]++;
							}

							else if (EventMap[command[0]] == OCEAN_EVENT_DUTY3)
							{
								seqPosM[curTrack]++;
							}

							else if (EventMap[command[0]] == OCEAN_EVENT_DUTY4)
							{
								seqPosM[curTrack]++;
							}

							else if (EventMap[command[0]] == OCEAN_EVENT_OLD_MODE)
							{
								noteMode = 1;
								if (tempoMarker < 1)
								{
									if (songTempo <= 1)
									{
										tempo = 80;
									}
									else
									{
										tempo = (60 - (songTempo + 1)) * 1.9;
									}
									ctrlMidPos++;
									valSize = WriteDeltaTime(ctrlMidData, ctrlMidPos, ctrlDelay);
									ctrlDelay = 0;
									ctrlMidPos += valSize;
									WriteBE24(&ctrlMidData[ctrlMidPos], 0xFF5103);
									ctrlMidPos += 3;
									WriteBE24(&ctrlMidData[ctrlMidPos], 60000000 / tempo);
									ctrlMidPos += 2;
									tempoMarker++;
								}

								seqPosM[curTrack]++;
							}

							/*Unknown command*/
							else
							{
								seqPosM[curTrack]++;
							}
						}
					}
					seqTime += 5;
					ctrlDelay += 5;
				}


			}
			else
			{
				songEnd = 1;
			}

		}

		for (curTrack = 0; curTrack < trackCnt; curTrack++)
		{
			if (holdNotes[curTrack] == 1)
			{
				tempPos = WriteNoteEventAltOff(multiMidData[curTrack], midPosM[curTrack], curNotes[curTrack], curNoteLens[curTrack], curDelays[curTrack], firstNotes[curTrack], curTrack, curInsts[curTrack]);
				holdNotes[curTrack] = 0;
				curDelays[curTrack] = 0;
				midPosM[curTrack] = tempPos;
			}
			/*End of track*/
			WriteBE32(&multiMidData[curTrack][midPosM[curTrack]], 0xFF2F00);
			midPosM[curTrack] += 4;
			firstNotes[curTrack] = 0;

			/*Calculate MIDI channel size*/
			trackSizes[curTrack] = midPosM[curTrack] - midTrackBase;
			WriteBE16(&multiMidData[curTrack][midTrackBase - 2], trackSizes[curTrack]);
		}

		/*End of control track*/
		ctrlMidPos++;
		WriteBE32(&ctrlMidData[ctrlMidPos], 0xFF2F00);
		ctrlMidPos += 4;

		/*Calculate MIDI channel size*/
		ctrlTrackSize = ctrlMidPos - ctrlMidTrackBase;
		WriteBE16(&ctrlMidData[ctrlMidTrackBase - 2], ctrlTrackSize);

		if (multiBanks == 0)
		{
			sprintf(outfile, "song%d.mid", songNum);
		}
		else
		{
			sprintf(outfile, "Bank %i/song%d.mid", (curBank + 1), songNum);
		}
		fwrite(ctrlMidData, ctrlMidPos, 1, mid);

		for (curTrack = 0; curTrack < 4; curTrack++)
		{
			fwrite(multiMidData[curTrack], midPosM[curTrack], 1, mid);
			free(multiMidData[curTrack]);
		}
		free(ctrlMidData);
		fclose(mid);
	}
}
