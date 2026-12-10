/*Gerard Gourley*/
#include <stdio.h>
#include <string.h>
#include <direct.h>
#include "SHARED.H"
#include "GOURLEY.H"

#define bankSize 16384

FILE* rom, * mid, * cfg;
long bank;
long offset;
int i, j;
char outfile[1000000];
int songNum;
long songPtrs[4];
int numSongs;
int songBank;
long bankAmt;
int curTrack;
int curVol;
int curInst;
int drvVers;
int progBank;
int fileExit;
int exitError;

/*Strings to check in CFG*/
char string1[100];
char string2[100];
char GourleycheckStrings[6][100] = { "numSongs=", "bank=", "chan1=", "chan2=", "chan3=", "chan4=" };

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
unsigned int WriteNoteEventOn(unsigned char* buffer, unsigned int pos, unsigned int note, int length, int delay, int firstNote, int curChan, int inst);
unsigned int WriteNoteEventOff(unsigned char* buffer, unsigned int pos, unsigned int note, int length, int delay, int firstNote, int curChan, int inst);
int WriteDeltaTime(unsigned char* buffer, unsigned int pos, unsigned int value);
void Gourleysong2mid(int songNum, long songPtrs[4]);

void GourleyProc(char parameters[4][100])
{
	drvVers = GOURLEY_VER_STD;
	curVol = 120;
	curInst = 0;

	if ((cfg = fopen(parameters[0], "r")) == NULL)
	{
		printf("ERROR: Unable to open configuration file %s!\n", parameters[0]);
		exit(1);
	}
	else
	{
		fileExit = 0;
		exitError = 0;
		songNum = 1;

		/*Get the total number of songs*/
		fgets(string1, 10, cfg);

		if (memcmp(string1, GourleycheckStrings[0], 1))
		{
			printf("ERROR: Invalid CFG data!\n");
			exit(1);

		}
		fgets(string1, 5, cfg);
		numSongs = strtol(string1, NULL, 16);
		printf("Total # of songs: %i\n", numSongs);

		/*Skip new line*/
		fgets(string1, 2, cfg);

		/*Repeat for every song*/
		while (fileExit == 0 && exitError == 0)
		{
			if (songNum > numSongs)
			{
				fileExit = 1;
			}

			if (fileExit == 0)
			{
				/*Skip new line*/
				fgets(string1, 2, cfg);
				/*Skip the first line*/
				fgets(string1, 12, cfg);

				/*Get the bank of each song*/
				fgets(string1, 6, cfg);
				if (memcmp(string1, GourleycheckStrings[1], 1))
				{
					exitError = 1;
				}
				fgets(string1, 5, cfg);
				{
					songBank = strtol(string1, NULL, 16);
				}

				printf("Song %i bank: %01X\n", songNum, songBank);

				/*Copy the ROM's bank data into RAM*/

				if (songBank < 0x02)
				{
					songBank = 0x02;
				}
				bankAmt = bankSize;

				fseek(rom, 0, SEEK_SET);
				romData = (unsigned char*)malloc(bankSize * 2);
				fread(romData, 1, bankSize, rom);
				fseek(rom, ((songBank - 1) * bankSize), SEEK_SET);
				fread(romData + bankSize, 1, bankSize, rom);

				/*Skip new line*/
				fgets(string1, 2, cfg);

				/*Now get the channel pointers*/
				for (curTrack = 0; curTrack < 4; curTrack++)
				{
					fgets(string1, 7, cfg);
					fgets(string1, 5, cfg);
					songPtrs[curTrack] = strtol(string1, NULL, 16);
					printf("Song %i channel %i: 0x%04X\n", songNum, (curTrack + 1), songPtrs[curTrack]);
					fgets(string1, 2, cfg);
				}

				Gourleysong2mid(songNum, songPtrs);
				free(romData);
				songNum++;
			}
		}

		fclose(cfg);
	}
}

/*Convert the song data to MIDI*/
void Gourleysong2mid(int songNum, long songPtrs[4])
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

	unsigned int ctrlMidPos = 0;
	long ctrlMidTrackBase = 0;

	int valSize = 0;

	long trackSize = 0;

	unsigned int curNote = 0;
	int curNoteLen = 0;
	int lastNote = 0;

	int tempo = 0;

	int tempByte = 0;
	long tempPos = 0;

	int curInst = 0;

	unsigned long seqPos = 0;

	unsigned char command[4];

	int firstNote = 1;

	int timeVal = 0;

	int holdNote = 0;

	int volVal = 0;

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
		case GOURLEY_VER_STD:
			/*Fall-through*/
		default:
			GOURLEY_STATUS_NOTE_MIN = 0x00;
			GOURLEY_STATUS_NOTE_MAX = 0x47;
			GOURLEY_STATUS_REST = 0x48;
			EventMap[0x00] = GOURLEY_EVENT_NOTE;
			EventMap[0x01] = GOURLEY_EVENT_DUTY;
			EventMap[0x02] = GOURLEY_EVENT_ENV;
			EventMap[0x03] = GOURLEY_EVENT_SWEEP;
			EventMap[0x04] = GOURLEY_EVENT_STOP;
			EventMap[0x0A] = GOURLEY_EVENT_NOP1;
			break;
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
			volVal = 0xF0;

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

			seqPos = songPtrs[curTrack];
			seqEnd = 0;

			/*First, get opening delay*/
			curDelay += ((romData[seqPos] + 1) * 5);
			masterDelay += ((romData[seqPos] + 1) * 5);

			seqPos++;

			while (seqEnd == 0 && midPos < 48000 && ctrlDelay < 110000 && seqPos < 0x8000)
			{
				command[0] = romData[seqPos];
				command[1] = romData[seqPos + 1];
				command[2] = romData[seqPos + 2];
				command[3] = romData[seqPos + 3];

				if (EventMap[command[0]] == GOURLEY_EVENT_UNKNOWN1 || EventMap[command[0]] == GOURLEY_EVENT_NOP1)
				{
					curDelay += ((command[2] + 1) * 5);

					seqPos += 3;
				}

				else if (EventMap[command[0]] == GOURLEY_EVENT_NOTE)
				{

					if (command[1] < GOURLEY_STATUS_REST)
					{
						curNote = command[1] + 24;
						curNoteLen = (command[2] + 1) * 5;

						if (curTrack != 2)
						{
							curNote += 12;
						}
						tempPos = WriteNoteEvent(midData, midPos, curNote, curNoteLen, curDelay, firstNote, curTrack, curInst);
						firstNote = 0;
						holdNote = 1;
						curDelay = 0;
						midPos = tempPos;
					}
					else
					{
						curNoteLen = (command[2] + 1) * 5;
						curDelay += curNoteLen;
						masterDelay += curNoteLen;
					}
					seqPos += 3;
				}

				else if (EventMap[command[0]] == GOURLEY_EVENT_DUTY)
				{
					curDelay += ((command[2] + 1) * 5);

					seqPos += 3;
				}

				else if (EventMap[command[0]] == GOURLEY_EVENT_ENV)
				{

					if (curTrack < 2)
					{
						curVol = (command[1] & 0xF0) / 2;
					}

					if (curVol > 120)
					{
						curVol = 120;
					}

					if (curVol < 1)
					{
						curVol = 1;
					}

					curDelay += ((command[2] + 1) * 5);

					seqPos += 3;
				}

				else if (EventMap[command[0]] == GOURLEY_EVENT_SWEEP)
				{
					curDelay += ((command[2] + 1) * 5);

					seqPos += 3;
				}

				else if (EventMap[command[0]] == GOURLEY_EVENT_STOP)
				{
					seqEnd = 1;
				}

				/*Unknown command*/
				else
				{
					curDelay += ((command[2] + 1) * 5);

					seqPos += 3;
				}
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
	}

}