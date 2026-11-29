/*Wizard*/
#include <stdio.h>
#include <string.h>
#include <direct.h>
#include <stdlib.h>
#include <stddef.h>
#include "SHARED.H"
#include "WIZARD.H"

#define bankSize 16384

FILE* rom, * mid;
long bank;
long offset;
long tablePtrLoc;
long tableOffset;
long seqPtrLoc;
long seqOffset;
int i, j;
char outfile[1000000];
int songNum;
long songPtr;
long seqPtrs[4];
int isSFX;
long songTempo;
long nextPtr;
long endPtr;
long bankAmt;
int curVol;
int curInst;
int drvVers;
int foundTable;
int trackFmt;
int songBase;
int progBank;

const char WizardMagicBytes[6] = { 0x09, 0x09, 0x2A, 0x66, 0x6F, 0x7E };

unsigned char* romData;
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
void Wizardsong2mid(int songNum, long songPtr);

void WizardProc(int bank)
{
	drvVers = WIZARD_VER_STD;
	curVol = 120;
	curInst = 0;
	foundTable = 0;

	if (bank < 0x02)
	{
		bank = 0x02;
	}

	bankAmt = bankSize;
	fseek(rom, 0, SEEK_SET);
	romData = (unsigned char*)malloc(bankSize * 2);
	fread(romData, 1, bankSize, rom);
	fseek(rom, ((bank - 1) * bankSize), SEEK_SET);
	fread(romData + bankSize, 1, bankSize, rom);

	/*Try to search the bank for song pattern table loader*/
	for (i = bankSize; i < (bankSize * 2); i++)
	{
		if (!memcmp(&romData[i], WizardMagicBytes, 6) && foundTable != 1)
		{
			tablePtrLoc = i - 2;
			printf("Found pointer to song table at address 0x%04X!\n", tablePtrLoc);
			tableOffset = ReadLE16(&romData[tablePtrLoc]);
			printf("Song table starts at 0x%04X...\n", tableOffset);
			foundTable = 1;
			break;
		}
	}

	if (foundTable == 1)
	{
		i = tableOffset;
		songNum = 1;

		while ((ReadLE16(&romData[i])) >= 0x1000 && (ReadLE16(&romData[i])) < (bankSize * 2))
		{
			songPtr = ReadLE16(&romData[i]);
			printf("Song %i: 0x%04X\n", songNum, songPtr);
			Wizardsong2mid(songNum, songPtr);
			i += 2;
			songNum++;
		}
		free(romData);
	}

	else
	{
		free(romData);
		fclose(rom);
		printf("ERROR: Magic bytes not found!\n");
		exit(1);
	}

}

/*Convert the song data to MIDI*/
void Wizardsong2mid(int songNum, long songPtr)
{
	static const char* TRK_NAMES[4] = { "Square 1", "Square 2", "Wave", "Noise" };
	long romPos = 0;
	unsigned int midPos = 0;
	int trackCnt = 4;
	int curTrack = 0;
	int curSeq = 0;
	long midTrackBase = 0;
	unsigned int curDelay = 0;
	int midChan = 0;
	int seqEnd = 0;
	int trackEnd = 0;
	int noteTrans = 0;
	int ticks = 120;
	int k = 0;
	int repeats[6][2];
	int repeatNum;
	int jumpTimes;
	long lenTab;
	int noteVal;
	int noteDur;
	int noteDurVal = 255;
	int mask;
	int maskArray[4];

	unsigned int ctrlMidPos = 0;
	long ctrlMidTrackBase = 0;

	int valSize = 0;

	long trackSize = 0;

	unsigned int curNote = 0;
	int curNoteLen = 0;
	int lastNote = 0;

	int tempByte = 0;
	long tempPos = 0;

	long tempo = 0;

	int curInst = 0;

	unsigned long seqPos = 0;

	unsigned char command[4];
	unsigned char lowNibble = 0;
	unsigned char highNibble = 0;

	signed int transpose = 0;

	int firstNote = 1;

	int timeVal = 0;

	int holdNote = 0;
	int octave = 0;
	int noteLenAdd = 0;
	int volVal = 0;

	int tie = 0;
	int defaultLen = 1;

	int inMacro = 0;
	int macros[3];
	int gate;
	int remDelay;

	midPos = 0;
	ctrlMidPos = 0;
	unsigned int ctrlDelay = 0;
	unsigned int masterDelay = 0;

	midLength = 0x10000;
	midData = (unsigned char*)malloc(midLength);

	ctrlMidData = (unsigned char*)malloc(midLength);

	for (j = 0; j < midLength; j++)
	{
		midData[j] = 0;
		ctrlMidData[j] = 0;
	}

	sprintf(outfile, "song%d.mid", songNum);
	if ((mid = fopen(outfile, "wb")) == NULL)
	{
		printf("ERROR: Unable to write to file song%d.mid!\n", songNum);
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

		tempo = 150;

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
		case WIZARD_VER_STD:
			/*Fall-through*/
		default:
			WIZARD_STATUS_NOTE_MIN = 0x00;
			WIZARD_STATUS_NOTE_MAX = 0x7C;
			WIZARD_STATUS_RAW_NOTE = 0x7D;
			WIZARD_STATUS_TIE = 0x7E;
			WIZARD_STATUS_REST = 0x7F;
			EventMap[0x80] = WIZARD_EVENT_STOP;
			EventMap[0x81] = WIZARD_EVENT_VOL;
			EventMap[0x82] = WIZARD_EVENT_REPEAT_START;
			EventMap[0x83] = WIZARD_EVENT_REPEAT_END;
			EventMap[0x84] = WIZARD_EVENT_WAVEFORM;
			EventMap[0x85] = WIZARD_EVENT_JUMP;
			EventMap[0x86] = WIZARD_EVENT_CALL;
			EventMap[0x87] = WIZARD_EVENT_RETURN;
			EventMap[0x88] = WIZARD_EVENT_VOL_ENV;
			EventMap[0x89] = WIZARD_EVENT_PITCH_ENV;
			EventMap[0x8A] = WIZARD_EVENT_PAN_L;
			EventMap[0x8B] = WIZARD_EVENT_PAN_R;
			EventMap[0x8C] = WIZARD_EVENT_PAN_LR;
			EventMap[0x8D] = WIZARD_EVENT_NOP;
			EventMap[0x8E] = WIZARD_EVENT_NOP;
			EventMap[0x8F] = WIZARD_EVENT_NOP;
			EventMap[0x90] = WIZARD_EVENT_DUTY;
			EventMap[0x91] = WIZARD_EVENT_DUTY;
			EventMap[0x92] = WIZARD_EVENT_DUTY;
			EventMap[0x93] = WIZARD_EVENT_DUTY;
			break;
		}

		/*Get channel pointers*/
		romPos = songPtr;
		mask = romData[romPos];
		/*Try to get active channels for sound effects*/
		maskArray[3] = mask >> 7 & 1;
		maskArray[2] = mask >> 6 & 1;
		maskArray[1] = mask >> 5 & 1;
		maskArray[0] = mask >> 4 & 1;

		/*Otherwise, it is music*/
		if (maskArray[0] == 0 && maskArray[1] == 0 && maskArray[2] == 0 && maskArray[3] == 0)
		{
			maskArray[3] = mask >> 3 & 1;
			maskArray[2] = mask >> 2 & 1;
			maskArray[1] = mask >> 1 & 1;
			maskArray[0] = mask & 1;
			isSFX = 0;
		}
		else
		{
			isSFX = 1;
		}

		romPos++;

		for (curTrack = 0; curTrack < 4; curTrack++)
		{
			if (maskArray[curTrack] == 1)
			{
				seqPtrs[curTrack] = ReadLE16(&romData[romPos]);
				romPos += 2;
			}
			else
			{
				seqPtrs[curTrack] = 0x0000;
			}
		}

		for (curTrack = 0; curTrack < trackCnt; curTrack++)
		{
			firstNote = 1;
			/*Write MIDI chunk header with "MTrk"*/
			WriteBE32(&midData[midPos], 0x4D54726B);
			midPos += 8;
			midTrackBase = midPos;

			curDelay = 0;
			ctrlDelay = 0;
			masterDelay = 0;
			trackEnd = 0;

			curNote = 0;
			lastNote = 0;
			curNoteLen = 0;
			ctrlDelay = 0;
			masterDelay = 0;
			holdNote = 0;
			curVol = 120;
			noteLenAdd = 0;
			repeatNum = 0;
			jumpTimes = 0;
			volVal = 0xF0;
			inMacro = 0;
			defaultLen = 1;
			gate = 0;
			for (j = 0; j < 6; j++)
			{
				repeats[j][0] = 0;
				repeats[j][1] = 1;
			}

			for (j = 0; j < 3; j++)
			{
				macros[j] = 0;
			}

			/*Add track header*/
			valSize = WriteDeltaTime(midData, midPos, 0);
			midPos += valSize;
			WriteBE16(&midData[midPos], 0xFF03);
			midPos += 2;
			Write8B(&midData[midPos], strlen(TRK_NAMES[curTrack]));
			midPos++;
			sprintf((char*)&midData[midPos], TRK_NAMES[curTrack]);
			midPos += strlen(TRK_NAMES[curTrack]);

			/*Calculate MIDI channel size*/
			trackSize = midPos - midTrackBase;
			WriteBE16(&midData[midTrackBase - 2], trackSize);

			if (seqPtrs[curTrack] != 0x0000)
			{
				seqPos = seqPtrs[curTrack];
				seqEnd = 0;
			}
			else
			{
				seqEnd = 1;
			}

			while (seqEnd == 0 && midPos < 48000 && ctrlDelay < 110000 && seqPos < 0x8000)
			{
				command[0] = romData[seqPos];
				command[1] = romData[seqPos + 1];
				command[2] = romData[seqPos + 2];
				command[3] = romData[seqPos + 3];

				if (command[0] >= WIZARD_STATUS_NOTE_MIN && command[0] <= WIZARD_STATUS_NOTE_MAX)
				{
					if (holdNote == 1)
					{
						tempPos = WriteNoteEventAltOff(midData, midPos, curNote, curNoteLen, curDelay, firstNote, curTrack, curInst);
						curDelay = 0;
						holdNote = 0;
						midPos = tempPos;
					}
					curNote = command[0] - WIZARD_STATUS_NOTE_MIN;
					if (curTrack != 2)
					{
						curNote += 12;
					}
					curNoteLen = command[1] * 5;

					tempPos = WriteNoteEventAltOn(midData, midPos, curNote, curNoteLen, curDelay, firstNote, curTrack, curInst);
					firstNote = 0;
					holdNote = 1;
					midPos = tempPos;
					curDelay = curNoteLen;
					ctrlDelay += curNoteLen;

					seqPos += 2;
				}

				else if (command[0] == WIZARD_STATUS_RAW_NOTE)
				{
					if (holdNote == 1)
					{
						tempPos = WriteNoteEventAltOff(midData, midPos, curNote, curNoteLen, curDelay, firstNote, curTrack, curInst);
						curDelay = 0;
						holdNote = 0;
						midPos = tempPos;
					}
					curNote = command[1] - WIZARD_STATUS_NOTE_MIN;
					if (curTrack != 2)
					{
						curNote += 12;
					}
					curNoteLen = command[2] * 5;

					tempPos = WriteNoteEventAltOn(midData, midPos, curNote, curNoteLen, curDelay, firstNote, curTrack, curInst);
					firstNote = 0;
					holdNote = 1;
					midPos = tempPos;
					curDelay = curNoteLen;
					ctrlDelay += curNoteLen;
					seqPos += 3;
				}

				else if (command[0] == WIZARD_STATUS_TIE)
				{
					curNoteLen = command[1] * 5;
					curDelay += curNoteLen;
					ctrlDelay += curNoteLen;
					masterDelay += curNoteLen;
					seqPos += 2;
				}

				else if (command[0] == WIZARD_STATUS_REST)
				{
					if (holdNote == 1)
					{
						tempPos = WriteNoteEventAltOff(midData, midPos, curNote, curNoteLen, curDelay, firstNote, curTrack, curInst);
						curDelay = 0;
						holdNote = 0;
						midPos = tempPos;
					}
					curNoteLen = command[1] * 5;
					curDelay += curNoteLen;
					ctrlDelay += curNoteLen;
					masterDelay += curNoteLen;
					seqPos += 2;
				}

				else if (EventMap[command[0]] == WIZARD_EVENT_UNKNOWN0 || EventMap[command[0]] == WIZARD_EVENT_NOP)
				{
					seqPos++;
				}

				else if (EventMap[command[0]] == WIZARD_EVENT_STOP)
				{
					seqEnd = 1;
				}

				else if (EventMap[command[0]] == WIZARD_EVENT_VOL)
				{
					curVol = command[1] * 8;

					if (curVol > 120)
					{
						curVol = 120;
					}

					if (curVol < 1)
					{
						curVol = 1;
					}
					seqPos += 2;
				}

				else if (EventMap[command[0]] == WIZARD_EVENT_REPEAT_START)
				{
					if (repeatNum < 5)
					{
						repeatNum++;
						repeats[repeatNum][0] = seqPos + 2;
						repeats[repeatNum][1] = command[1];
						seqPos += 2;
					}
					else
					{
						seqEnd = 1;
					}
				}

				else if (EventMap[command[0]] == WIZARD_EVENT_REPEAT_END)
				{
					if (repeats[repeatNum][1] > 1)
					{
						seqPos = repeats[repeatNum][0];
						repeats[repeatNum][1]--;
					}
					else
					{
						seqPos++;

						if (repeatNum > 0)
						{
							repeats[repeatNum][1] = 0;
							repeatNum--;
						}
					}
				}

				else if (EventMap[command[0]] == WIZARD_EVENT_WAVEFORM)
				{
					seqPos += 2;
				}

				else if (EventMap[command[0]] == WIZARD_EVENT_JUMP)
				{
					if ((ReadLE16(&romData[seqPos + 1])) > seqPos)
					{
						seqPos = ReadLE16(&romData[seqPos + 1]);
					}
					else
					{
						seqEnd = 1;
					}
				}

				else if (EventMap[command[0]] == WIZARD_EVENT_CALL)
				{
					macros[0] = ReadLE16(&romData[seqPos + 1]);
					macros[1] = seqPos + 3;
					seqPos = macros[0];
				}

				else if (EventMap[command[0]] == WIZARD_EVENT_RETURN)
				{
					seqPos = macros[1];
				}

				else if (EventMap[command[0]] == WIZARD_EVENT_VOL_ENV)
				{
					seqPos += 2;
				}

				else if (EventMap[command[0]] == WIZARD_EVENT_PITCH_ENV)
				{
					seqPos += 2;
				}

				else if (EventMap[command[0]] == WIZARD_EVENT_PAN_L)
				{
					seqPos++;
				}

				else if (EventMap[command[0]] == WIZARD_EVENT_PAN_R)
				{
					seqPos++;
				}

				else if (EventMap[command[0]] == WIZARD_EVENT_PAN_LR)
				{
					seqPos++;
				}

				else if (EventMap[command[0]] == WIZARD_EVENT_DUTY)
				{
					seqPos++;
				}

				/*Unknown command*/
				else
				{
					seqPos++;
				}
			}

			if (holdNote == 1)
			{
				tempPos = WriteNoteEventAltOff(midData, midPos, curNote, curNoteLen, curDelay, firstNote, curTrack, curInst);
				curDelay = 0;
				holdNote = 0;
				midPos = tempPos;
			}
			/*End of track*/
			WriteBE32(&midData[midPos], 0xFF2F00);
			midPos += 4;

			/*Calculate MIDI channel size*/
			trackSize = midPos - midTrackBase;
			WriteBE16(&midData[midTrackBase - 2], trackSize);

		}

		/*End of control track*/
		ctrlMidPos++;
		WriteBE32(&ctrlMidData[ctrlMidPos], 0xFF2F00);
		ctrlMidPos += 4;

		/*Calculate MIDI channel size*/
		trackSize = ctrlMidPos - ctrlMidTrackBase;
		WriteBE16(&ctrlMidData[ctrlMidTrackBase - 2], trackSize);

		sprintf(outfile, "song%d.mid", songNum);
		fwrite(ctrlMidData, ctrlMidPos, 1, mid);
		fwrite(midData, midPos, 1, mid);
		free(midData);
		free(ctrlMidData);
		fclose(mid);
	}
}