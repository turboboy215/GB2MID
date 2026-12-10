/*RARE*/
#include <stdio.h>
#include <string.h>
#include <direct.h>
#include "SHARED.H"
#include "RARE.H"

#define bankSize 16384

FILE* rom, * mid, * cfg;
long bank;
long tablePtrLoc;
long tableOffset;
long tempoTablePtrLoc;
long tempoTableOffset;
int i, j;
char outfile[1000000];
int songNum;
int numSongs;
long songPtrs[4];
long firstPtrs[4];
long curSpeed;
int progBank;
long bankAmt;
long nextPtr;
int masterBank;
int cfgPtr;
int exitError;
int fileExit;
int foundTable;
int ptrOverride;
int bankOverride;
long base;
long subBase;
int curTrack;
int tempoPos;
int tempo;
int drvVers;
int curVol;
int curInst;
int ptrFmt;
int songBank;
int songTempo;

const unsigned char RAREMagicBytes[7] = { 0x69, 0x26, 0x00, 0x29, 0x29, 0x29, 0x01 };
const unsigned char RAREMagicBytes2[8] = { 0x00, 0x29, 0x29, 0x44, 0x4D, 0x29, 0x09, 0x01 };
const unsigned char RAREMagicBytesTempo[8] = { 0xE0, 0x10, 0x18, 0xBD, 0x4F, 0xAF, 0x47, 0x21 };
const unsigned char RAREMagicBytesTempo2[7] = { 0xE0, 0x10, 0xC9, 0x4F, 0x06, 0x00, 0x21 };
const unsigned char RAREMagicBytesTempo3[8] = { 0xE0, 0x10, 0x18, 0xB9, 0x4F, 0xAF, 0x47, 0x21 };
const unsigned char RAREMagicBytesTempo4[6] = { 0xE0, 0x1C, 0xE0, 0x21, 0x47, 0x21 };
const unsigned char RAREMagicBytesTempo5[6] = { 0xD0, 0xC9, 0x4F, 0x06, 0x00, 0x21 };
const unsigned char RAREMagicBytesTempo6[7] = { 0xDE, 0xCD, 0x32, 0x4A, 0xAF, 0x47, 0x21 };
const unsigned char RAREMagicBytesTempo7[8] = { 0xCD, 0x2C, 0x00, 0xF1, 0x4F, 0xAF, 0x47, 0x21 };
const unsigned char RAREMagicBytesTempo8[8] = { 0x47, 0xEA, 0x03, 0xDE, 0xEA, 0x00, 0xDE, 0x21 };
const unsigned char RAREMagicBytesTempo9[8] = { 0x47, 0xEA, 0x83, 0xCF, 0xEA, 0x84, 0xCF, 0x21 };

const int DKL1NoteVals1[48][2] = {
	/*0xD0-0xD5*/
	{ 0x04, 0xA2 },{ 0x04, 0xA0 },{ 0x04, 0x9D },{ 0x04, 0x9E },{ 0x04, 0x9B },{ 0x04, 0x96 },
	/*0xD6-0xDB*/
	{ 0x08, 0x9B },{ 0x08, 0x99 },{ 0x04, 0xA5 },{ 0x04, 0x99 },{ 0x08, 0x8A },{ 0x08, 0x96 },
	/*0xDC-0xDF*/
	{ 0x08, 0xA2 },{ 0x04, 0xA7 },{ 0x08, 0xC5 },{ 0x08, 0x88 },
	/*0xE0-0xE5*/
	{ 0x08, 0x8D },{ 0x08, 0xA5 },{ 0x08, 0x94 },{ 0x08, 0x9E },{ 0x08, 0xCD },{ 0x08, 0xA0 },
	/*0xE6-0xEB*/
	{ 0x04, 0xA3 },{ 0x04, 0xA9 },{ 0x08, 0x8F },{ 0x08, 0x86 },{ 0x08, 0xA9 },{ 0x04, 0x98 },
	/*0xEC-0xEF*/
	{ 0x08, 0x91 },{ 0x08, 0xA4 },{ 0x08, 0x9D },{ 0x08, 0x85 },
	/*0xF0-0xF5*/
	{ 0x08, 0x92 },{ 0x04, 0xC5 },{ 0x04, 0x94 },{ 0x04, 0x8A },{ 0x04, 0x86 },{ 0x08, 0xA7 },
	/*0xF6-0xFB*/
	{ 0x08, 0x9A },{ 0x04, 0xC0 },{ 0x04, 0xAE },{ 0x04, 0xAA },{ 0x04, 0x9A },{ 0x03, 0x96 },
	/*0xFC-0xFF*/
	{ 0x04, 0x83 },{ 0x02, 0x96 },{ 0x04, 0x91 },{ 0x04, 0x92 }
};

const int DKL1NoteVals2[64][2] = {
	/*0x50-0x55*/
	{ 0x08, 0x9F },{ 0x08, 0x98 },{ 0x04, 0xA6 },{ 0x08, 0xAA },{ 0x04, 0xAC },{ 0x05, 0xC3 },
	/*0x56-0x5B*/
	{ 0x08, 0xA6 },{ 0x08, 0xA3 },{ 0x05, 0xCD },{ 0x0C, 0xA3 },{ 0x08, 0x89 },{ 0x04, 0xA4 },
	/*0x5C-0x5F*/
	{ 0x05, 0x9E },{ 0x10, 0x94 },{ 0x0C, 0xA0 },{ 0x0C, 0x9E },
	/*0x60-0x65*/
	{ 0x05, 0x96 },{ 0x04, 0x8F },{ 0x04, 0x8D },{ 0x02, 0x9B },{ 0x01, 0xC5 },{ 0x0C, 0xA2 },
	/*0x66-0x6B*/
	{ 0x0C, 0x96 },{ 0x08, 0xA8 },{ 0x08, 0x9C },{ 0x08, 0x97 },{ 0x08, 0x8C },{ 0x04, 0x97 },
	/*0x6C-0x6F*/
	{ 0x02, 0xA0 },{ 0x10, 0x8D },{ 0x0C, 0xA7 },{ 0x08, 0x8B },
	/*0x70-0x75*/
	{ 0x06, 0xA0 },{ 0x05, 0xA2 },{ 0x05, 0x9C },{ 0x10, 0xC5 },{ 0x10, 0xA5 },{ 0x08, 0x95 },
	/*0x76-0x7B*/
	{ 0x05, 0xC2 },{ 0x03, 0x9B },{ 0x04, 0xC1 },{ 0x10, 0x92 },{ 0x0C, 0x99 },{ 0x0C, 0x8D },
	/*0x7C-0x7F*/
	{ 0x08, 0xC1 },{ 0x08, 0xA1 },{ 0x08, 0x81 },{ 0x04, 0xCD }
};

char string1[100];
char string2[100];
char RAREcheckStrings[6][100] = { "masterBank=", "numSongs=", "bank=", "base=", "auto", "version=" };
unsigned char* romData;
unsigned char* exRomData;
unsigned char* songData;
/*Each channel can read its own ROM bank (Perfect Dark, Mickey's Racing Adventure/Speedway USA), so each gets its own copy of the song data*/
unsigned char* songDataCh[4];
int chanBank[4];
/*The bank holding the song and tempo tables (Perfect Dark and the Mickey games keep them outside the driver bank)*/
unsigned char* tableData;
int tableBank;
/*Donkey Kong Country: one ROM bank per song, from a table in bank 0*/
long songBankTableOffset;
unsigned char* cfgData;
unsigned char* midData;
unsigned char* ctrlMidData;

long midLength;

/*Loop detection: time at which each position of a channel's main stream was first played (-1 = not yet)*/
long* visitTime;
/*Per channel: 1 if the channel loops, and the time at which it first reaches its loop jump (or its end)*/
int trackLoops[4];
long trackEndTime[4];
long trackLoopJump[4];

/*Global transpose (snd_transpose_all) events, gathered in pass 1 and applied to the other channels in pass 2*/
#define MAX_GLOBAL_TRANSPOSE 4096
long gtTime[MAX_GLOBAL_TRANSPOSE];
int gtChan[MAX_GLOBAL_TRANSPOSE];
int gtVal[MAX_GLOBAL_TRANSPOSE];
int gtDone[MAX_GLOBAL_TRANSPOSE];
int gtCount;

/*Function prototypes*/
unsigned short ReadLE16(unsigned char* Data);
unsigned short ReadBE16(unsigned char* Data);
void Write8B(unsigned char* buffer, unsigned int value);
void WriteBE32(unsigned char* buffer, unsigned long value);
void WriteBE24(unsigned char* buffer, unsigned long value);
void WriteBE16(unsigned char* buffer, unsigned int value);
unsigned int RAREWriteNoteEvent(unsigned char* buffer, unsigned int pos, unsigned int note, int length, int delay, int firstNote, int curChan, int inst);
int RAREWriteDeltaTime(unsigned char* buffer, unsigned int pos, unsigned int value);
unsigned int RAREWriteVolEvent(unsigned char* buffer, unsigned int pos, int vol, int delay, int curChan);
int RAREGetMidiVol(int curTrack, int volNibble);
unsigned short RAREReadJumpAddr(unsigned char* Data);
void RAREcopyData(unsigned char* source, unsigned char* dest, long dataStart, long destStart);
void RAREsong2mid(int songNum, long songPtrs[4]);
int RAREVarLenSize(unsigned int value);
void RARELoadChannelData(int chan, int romBank, int override, long overrideSrc, long overrideDest);

unsigned int RAREWriteNoteEvent(unsigned char* buffer, unsigned int pos, unsigned int note, int length, int delay, int firstNote, int curChan, int inst)
{
	int deltaValue;
	deltaValue = RAREWriteDeltaTime(buffer, pos, delay);
	pos += deltaValue;

	if (firstNote == 1)
	{
		if (curChan != 3)
		{
			Write8B(&buffer[pos], 0xC0 | curChan);
		}
		else
		{
			Write8B(&buffer[pos], 0xC9);
		}

		Write8B(&buffer[pos + 1], inst);
		Write8B(&buffer[pos + 2], 0);

		pos += 3;
	}

	/*Always write the note-on status, since a volume event may come between notes*/
	if (curChan != 3)
	{
		Write8B(&buffer[pos], 0x90 | curChan);
	}
	else
	{
		Write8B(&buffer[pos], 0x99);
	}
	pos++;

	Write8B(&buffer[pos], note);
	pos++;
	Write8B(&buffer[pos], curVol);
	pos++;

	deltaValue = RAREWriteDeltaTime(buffer, pos, length);
	pos += deltaValue;

	Write8B(&buffer[pos], note);
	pos++;
	Write8B(&buffer[pos], 0);
	pos++;

	return pos;

}

int RAREWriteDeltaTime(unsigned char* buffer, unsigned int pos, unsigned int value)
{
	unsigned char valSize;
	unsigned char* valData;
	unsigned int tempLen;
	unsigned int curPos;

	valSize = 0;
	tempLen = value;

	/*A delta time of 0 is a single 0 byte*/
	if (value == 0)
	{
		buffer[pos] = 0;
		return 1;
	}


	while (tempLen != 0)
	{
		tempLen >>= 7;
		valSize++;
	}

	valData = &buffer[pos];
	curPos = valSize;
	tempLen = value;

	while (tempLen != 0)
	{
		curPos--;
		valData[curPos] = 128 | (tempLen & 127);
		tempLen >>= 7;
	}

	valData[valSize - 1] &= 127;

	pos += valSize;

	if (value == 0)
	{
		valSize = 1;
	}
	return valSize;
}

/*Write a MIDI channel volume (CC 7) event*/
unsigned int RAREWriteVolEvent(unsigned char* buffer, unsigned int pos, int vol, int delay, int curChan)
{
	pos += RAREWriteDeltaTime(buffer, pos, delay);

	if (curChan != 3)
	{
		Write8B(&buffer[pos], 0xB0 | curChan);
	}
	else
	{
		Write8B(&buffer[pos], 0xB9);
	}
	Write8B(&buffer[pos + 1], 0x07);
	Write8B(&buffer[pos + 2], vol);
	pos += 3;

	return pos;
}

/*Convert the driver's volume (the high nibble of NRx2, as in CH_VOL_SET) to a MIDI volume*/
int RAREGetMidiVol(int curTrack, int volNibble)
{
	/*The driver writes NRx2 = (envelope & $0F) | volume for every channel, so on the wave channel
	  the nibble lands in NR32: bits 5-6 = output level (0 = mute, 1 = 100%, 2 = 50%, 3 = 25%)*/
	static const int waveLevels[4] = { 0, 127, 64, 32 };

	if (curTrack == 2)
	{
		return waveLevels[(volNibble >> 1) & 3];
	}
	else
	{
		return (volNibble * 127) / 15;
	}
}

/*Read a jump address: little-endian up to Battletoads, big-endian from Ragnarok's World on*/
unsigned short RAREReadJumpAddr(unsigned char* Data)
{
	if (drvVers <= RARE_VER_BJ)
	{
		return ReadLE16(Data);
	}
	else
	{
		return ReadBE16(Data);
	}
}

void RAREProc(char parameters[4][100])
{
	long k;
	drvVers = RARE_VER_SRCPA;
	curInst = 0;
	curVol = 120;
	foundTable = 0;
	progBank = 0;

	if ((cfg = fopen(parameters[0], "r")) == NULL)
	{
		printf("ERROR: Unable to open configuration file %s!\n", parameters[0]);
		exit(1);
	}
	else
	{
		/*Get the "master bank" value*/
		fgets(string1, 12, cfg);

		if (memcmp(string1, RAREcheckStrings[0], 1))
		{
			printf("ERROR: Invalid CFG data!\n");
			exit(1);

		}
		fgets(string1, 3, cfg);
		masterBank = strtol(string1, NULL, 16);
		printf("Master bank: %01X\n", masterBank);

		/*Skip new line*/
		fgets(string1, 2, cfg);
		/*Get the total number of songs*/
		fgets(string1, 10, cfg);

		if (memcmp(string1, RAREcheckStrings[1], 1))
		{
			printf("ERROR: Invalid CFG data!\n");
			exit(1);

		}
		fgets(string1, 3, cfg);
		numSongs = strtod(string1, NULL);
		printf("Total # of songs: %i\n", numSongs);

		/*Skip new line*/
		fgets(string1, 2, cfg);
		/*Get the driver/game version number*/
		fgets(string1, 9, cfg);

		if (memcmp(string1, RAREcheckStrings[5], 1))
		{
			printf("ERROR: Invalid CFG data!\n");
			exit(1);

		}
		fgets(string1, 3, cfg);
		drvVers = strtol(string1, NULL, 16);
		printf("Version: %i\n", drvVers);

		if (masterBank < 0x02)
		{
			masterBank = 0x02;
		}

		bankAmt = bankSize;

		fseek(rom, 0, SEEK_SET);
		romData = (unsigned char*)malloc(bankSize * 2);
		fread(romData, 1, bankSize, rom);
		fseek(rom, ((masterBank - 1) * bankSize), SEEK_SET);
		fread(romData + bankSize, 1, bankSize, rom);

		/*Try to search the bank for base table*/
		for (i = 0; i < (bankSize * 2); i++)
		{
			if ((!memcmp(&romData[i], RAREMagicBytes, 7)) && foundTable != 1)
			{
				tablePtrLoc = i + 7;
				printf("Found pointer to song table at address 0x%04X!\n", tablePtrLoc);
				tableOffset = ReadLE16(&romData[tablePtrLoc]);
				printf("Song table starts at 0x%04X...\n", tableOffset);
				break;
			}
		}

		/*Another version*/
		for (i = 0; i < (bankSize * 2); i++)
		{
			if ((!memcmp(&romData[i], RAREMagicBytes2, 8)) && foundTable != 1)
			{
				tablePtrLoc = i + 8;
				printf("Found pointer to song table at address 0x%04X!\n", tablePtrLoc);
				tableOffset = ReadLE16(&romData[tablePtrLoc]);
				printf("Song table starts at 0x%04X...\n", tableOffset);
				ptrFmt = 2;
				break;
			}
		}

		/*Now search for the tempo table*/
		for (i = 0; i < (bankSize * 2); i++)
		{
			if (!memcmp(&romData[i], RAREMagicBytesTempo, 8))
			{
				tempoTablePtrLoc = i + 8;
				printf("Found pointer to tempo table at address 0x%04X!\n", tempoTablePtrLoc);
				tempoTableOffset = ReadLE16(&romData[tempoTablePtrLoc]);
				printf("Tempo table starts at 0x%04X...\n", tempoTableOffset);
				break;
			}
		}

		/*Another method*/
		for (i = 0; i < (bankSize * 2); i++)
		{
			if (!memcmp(&romData[i], RAREMagicBytesTempo2, 7))
			{
				tempoTablePtrLoc = i + 7;
				printf("Found pointer to tempo table at address 0x%04X!\n", tempoTablePtrLoc);
				tempoTableOffset = ReadLE16(&romData[tempoTablePtrLoc]);
				printf("Tempo table starts at 0x%04X...\n", tempoTableOffset);
				break;
			}
		}

		/*Another method*/
		for (i = 0; i < (bankSize * 2); i++)
		{
			if (!memcmp(&romData[i], RAREMagicBytesTempo3, 8))
			{
				tempoTablePtrLoc = i + 8;
				printf("Found pointer to tempo table at address 0x%04X!\n", tempoTablePtrLoc);
				tempoTableOffset = ReadLE16(&romData[tempoTablePtrLoc]);
				printf("Tempo table starts at 0x%04X...\n", tempoTableOffset);
				break;
			}
		}

		/*Another method*/
		for (i = 0; i < (bankSize * 2); i++)
		{
			if (!memcmp(&romData[i], RAREMagicBytesTempo4, 6))
			{
				tempoTablePtrLoc = i + 6;
				printf("Found pointer to tempo table at address 0x%04X!\n", tempoTablePtrLoc);
				tempoTableOffset = ReadLE16(&romData[tempoTablePtrLoc]);
				printf("Tempo table starts at 0x%04X...\n", tempoTableOffset);
				break;
			}
		}

		/*Another method*/
		for (i = 0; i < (bankSize * 2); i++)
		{
			if (!memcmp(&romData[i], RAREMagicBytesTempo5, 6))
			{
				tempoTablePtrLoc = i + 6;
				printf("Found pointer to tempo table at address 0x%04X!\n", tempoTablePtrLoc);
				tempoTableOffset = ReadLE16(&romData[tempoTablePtrLoc]);
				printf("Tempo table starts at 0x%04X...\n", tempoTableOffset);
				break;
			}
		}

		/*Another method*/
		for (i = 0; i < (bankSize * 2); i++)
		{
			if (!memcmp(&romData[i], RAREMagicBytesTempo6, 7))
			{
				tempoTablePtrLoc = i + 7;
				printf("Found pointer to tempo table at address 0x%04X!\n", tempoTablePtrLoc);
				tempoTableOffset = ReadLE16(&romData[tempoTablePtrLoc]);
				printf("Tempo table starts at 0x%04X...\n", tempoTableOffset);
				break;
			}
		}

		/*Another method*/
		for (i = 0; i < (bankSize * 2); i++)
		{
			if (!memcmp(&romData[i], RAREMagicBytesTempo7, 8))
			{
				tempoTablePtrLoc = i + 8;
				printf("Found pointer to tempo table at address 0x%04X!\n", tempoTablePtrLoc);
				tempoTableOffset = ReadLE16(&romData[tempoTablePtrLoc]);
				printf("Tempo table starts at 0x%04X...\n", tempoTableOffset);
				break;
			}
		}

		/*Another method*/
		for (i = 0; i < (bankSize * 2); i++)
		{
			if (!memcmp(&romData[i], RAREMagicBytesTempo8, 8))
			{
				tempoTablePtrLoc = i + 8;
				printf("Found pointer to tempo table at address 0x%04X!\n", tempoTablePtrLoc);
				tempoTableOffset = ReadLE16(&romData[tempoTablePtrLoc]);
				printf("Tempo table starts at 0x%04X...\n", tempoTableOffset);
				break;
			}
		}

		/*Another method*/
		for (i = 0; i < (bankSize * 2); i++)
		{
			if (!memcmp(&romData[i], RAREMagicBytesTempo9, 8))
			{
				tempoTablePtrLoc = i + 8;
				printf("Found pointer to tempo table at address 0x%04X!\n", tempoTablePtrLoc);
				tempoTableOffset = ReadLE16(&romData[tempoTablePtrLoc]);
				printf("Tempo table starts at 0x%04X...\n", tempoTableOffset);
				break;
			}
		}

		/*The tables are normally in the driver bank. Perfect Dark and the Mickey games run the driver from WRAM and map
		  the table bank first (ld a,BANK ... ld [$2000],a just before the tempo table pointer), so look for that*/
		tableBank = masterBank;
		if (tempoTablePtrLoc > 0)
		{
			for (j = tempoTablePtrLoc - 4; j > tempoTablePtrLoc - 24 && j > 0; j--)
			{
				if (romData[j] == 0x3E && (j + 8) < tempoTablePtrLoc)
				{
					for (k = j + 2; k < j + 8; k++)
					{
						if (romData[k] == 0xEA && romData[k + 1] == 0x00 && romData[k + 2] == 0x20)
						{
							tableBank = romData[j + 1] + 1;
						}
					}
				}
				if (tableBank != masterBank)
				{
					break;
				}
			}
		}
		if (tableBank != masterBank)
		{
			printf("Song and tempo tables are in bank %02X\n", tableBank);
			tableData = (unsigned char*)malloc(bankSize * 2);
			fseek(rom, 0, SEEK_SET);
			fread(tableData, 1, bankSize, rom);
			fseek(rom, ((tableBank - 1) * bankSize), SEEK_SET);
			fread(tableData + bankSize, 1, bankSize, rom);
		}
		else
		{
			tableData = romData;
		}

		/*Donkey Kong Country: the bank of each song is in a table in bank 0 (ld a,[$4000] / push af / ld hl,TABLE)*/
		songBankTableOffset = 0;
		if (drvVers == RARE_VER_DKC)
		{
			for (j = 0; j < bankSize - 8; j++)
			{
				if (romData[j] == 0xFA && romData[j + 1] == 0x00 && romData[j + 2] == 0x40 && romData[j + 3] == 0xF5 && romData[j + 4] == 0x21 && romData[j + 7] == 0x09 && romData[j + 8] == 0x7E && romData[j + 9] == 0xEA && romData[j + 6] < 0x40)
				{
					songBankTableOffset = ReadLE16(&romData[j + 5]);
					printf("Song bank table starts at 0x%04X...\n", songBankTableOffset);
					break;
				}
			}
		}

		visitTime = (long*)malloc(0x10000 * sizeof(long));

		i = tableOffset;
		songNum = 1;
		tempoPos = tempoTableOffset;

		while (fileExit == 0 && exitError == 0)
		{
			bankOverride = 0;
			ptrOverride = 0;

			if (songNum > numSongs)
			{
				fileExit = 1;
			}
			if (fileExit == 0)
			{
				/*Skip new line*/
				fgets(string1, 2, cfg);
				/*Skip the first line*/
				fgets(string1, 10, cfg);

				/*Now look for the "bank"*/
				fgets(string1, 6, cfg);
				if (memcmp(string1, RAREcheckStrings[2], 1))
				{
					exitError = 1;
				}
				/*Check if the parameter is "auto" or not*/
				fgets(string1, 5, cfg);
				if (memcmp(string1, RAREcheckStrings[4], 1))
				{
					bankOverride = 1;
					bank = strtol(string1, NULL, 16);
				}
				/*Skip new line*/
				fgets(string1, 2, cfg);

				/*Now look for the "base"*/
				fgets(string1, 6, cfg);
				if (memcmp(string1, RAREcheckStrings[3], 1))
				{
					exitError = 1;
				}
				/*Check if the parameter is "auto" or not*/
				fgets(string1, 5, cfg);
				if (memcmp(string1, RAREcheckStrings[4], 1))
				{
					ptrOverride = 1;
					base = strtol(string1, NULL, 16);
				}

				if (bankOverride == 1)
				{
					songBank = bank;
				}
				else
				{
					songBank = masterBank;
				}

				if (ptrOverride == 0)
				{
					base = 0x4000;
					subBase = 0x4000;
				}
				else
				{
					/*The song is copied to RAM before it plays: base=DEST-SOURCE*/
					fgets(string1, 2, cfg);
					fgets(string1, 5, cfg);
					subBase = strtol(string1, NULL, 16);
				}

				/*Now get the pointers and the bank of each channel*/
				for (curTrack = 0; curTrack < 4; curTrack++)
				{
					if (ptrFmt == 2)
					{
						/*Perfect Dark/Mickey: bank (0-based), then the address*/
						chanBank[curTrack] = tableData[i] + 1;
						songPtrs[curTrack] = ReadLE16(&tableData[i + 1]);
						i += 3;
					}
					else
					{
						chanBank[curTrack] = songBank;
						songPtrs[curTrack] = ReadLE16(&tableData[i]);
						i += 2;
					}

					if (drvVers == RARE_VER_DKC && songBankTableOffset != 0)
					{
						chanBank[curTrack] = romData[songBankTableOffset + songNum - 1] + 1;
					}

					/*A bank given in the CFG overrides the tables*/
					if (bankOverride == 1)
					{
						chanBank[curTrack] = bank;
					}

					RARELoadChannelData(curTrack, chanBank[curTrack], ptrOverride, subBase, base);
					printf("Song %i channel %i: bank %02X, 0x%04X\n", songNum, (curTrack + 1), chanBank[curTrack], songPtrs[curTrack]);
				}

				songTempo = tableData[tempoPos];
				printf("Song %i tempo: %01X\n", songNum, songTempo);
				tempoPos++;

				RAREsong2mid(songNum, songPtrs);
				songNum++;
				for (curTrack = 0; curTrack < 4; curTrack++)
				{
					free(songDataCh[curTrack]);
				}
			}
		}

		free(visitTime);
		if (tableData != romData)
		{
			free(tableData);
		}
		free(romData);
		fclose(cfg);
	}


}

/*Convert the song data to MIDI*/
void RAREsong2mid(int songNum, long songPtrs[4])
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
	int ticks = 120;
	int k = 0;
	int transpose;
	int macros[9][3];
	int inMacro;
	int pass;
	long songLen = 0;
	long ctrlStartPos;
	long startTempo;
	int startSongTempo;
	int noteLen;
	int volSet;
	int lastMidiVol;
	int midiVol;
	long cmdCount;
	int repeats[5][2];
	int repeatNum;
	int noteVal;
	int autoLen;
	int autoLenVal;
	int gate;
	int globalTranspose;

	unsigned int ctrlMidPos = 0;
	long ctrlMidTrackBase = 0;

	int valSize = 0;

	long trackSize = 0;

	unsigned int curNote = 0;
	int curVol = 0;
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

	int firstNote = 1;

	int timeVal = 0;

	int holdNote = 0;
	int octave = 0;
	int noteLenAdd = 0;
	int volVal = 0;

	int tie = 0;
	int defaultLen = 1;
	int altVol = 0;
	int altOn = 0;
	int transpose2 = 0;
	int repeatNoteTimes = 0;
	int repeatNote = 0;
	int repPlaying = 0;
	int jumpOK = 0;
	int loopACount = 0;
	long loopAPtr = 0;
	int loopBCount = 0;
	long loopBPtr = 0;
	long jsubRet = 0;
	long jsub2Ret = 0;
	int inJsub = 0;
	int dictNote = 0;
	int tieOn = 0;
	int tieFirst = 0;
	int tieNote = -1;
	long tieLen = 0;
	unsigned int tieOffPos = 0;
	unsigned int tieEndPos = 0;
	int dictLen = 0;
	int gtSwap;
	long gtTemp;
	int gtTempChan;
	int gtTempVal;
	int pitchBend;

	midPos = 0;
	ctrlMidPos = 0;
	unsigned int ctrlDelay = 0;
	unsigned int masterDelay = 0;

	midLength = 0x100000;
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
		RAREWriteDeltaTime(ctrlMidData, ctrlMidPos, 0);
		ctrlMidPos++;
		WriteBE16(&ctrlMidData[ctrlMidPos], 0xFF03);
		Write8B(&ctrlMidData[ctrlMidPos + 2], 0);
		ctrlMidPos += 2;

		if (songTempo > 1)
		{
			tempo = songTempo * 0.9;
		}
		else if (songTempo == 0)
		{
			tempo = 120;
		}

		/*Set initial tempo*/
		RAREWriteDeltaTime(ctrlMidData, ctrlMidPos, 0);
		ctrlMidPos++;
		WriteBE32(&ctrlMidData[ctrlMidPos], 0xFF5103);
		ctrlMidPos += 4;

		WriteBE24(&ctrlMidData[ctrlMidPos], 60000000 / tempo);
		ctrlMidPos += 3;

		/*Set time signature*/
		RAREWriteDeltaTime(ctrlMidData, ctrlMidPos, 0);
		ctrlMidPos++;
		WriteBE24(&ctrlMidData[ctrlMidPos], 0xFF5804);
		ctrlMidPos += 3;
		WriteBE32(&ctrlMidData[ctrlMidPos], 0x04021808);
		ctrlMidPos += 4;

		/*Set key signature*/
		RAREWriteDeltaTime(ctrlMidData, ctrlMidPos, 0);
		ctrlMidPos++;
		WriteBE24(&ctrlMidData[ctrlMidPos], 0xFF5902);
		ctrlMidPos += 4;

		switch (drvVers)
		{
		case RARE_VER_SRCPA:
			/*Fall-through*/
		default:
			RARE_STATUS_REST = 0x80;
			RARE_STATUS_NOTE_MIN = 0x81;
			RARE_STATUS_NOTE_MAX = 0xFF;
			RARE_STATUS_DRUM_NOTE_MIN = 0xC1;
			RARE_STATUS_DRUM_NOTE_MAX = 0xC8;
			EventMap[0x00] = RARE_EVENT_STOP;
			EventMap[0x01] = RARE_EVENT_JUMP;
			EventMap[0x02] = RARE_EVENT_WAVEFORM;
			EventMap[0x03] = RARE_EVENT_ENV;
			EventMap[0x04] = RARE_EVENT_CALL;
			EventMap[0x05] = RARE_EVENT_RETURN;
			EventMap[0x06] = RARE_EVENT_PAN_L;
			EventMap[0x07] = RARE_EVENT_PAN_R;
			EventMap[0x08] = RARE_EVENT_PAN_LR;
			EventMap[0x09] = RARE_EVENT_SWEEP;
			EventMap[0x0A] = RARE_EVENT_AUTO_LEN_ON;
			EventMap[0x0B] = RARE_EVENT_AUTO_LEN_OFF;
			EventMap[0x0C] = RARE_EVENT_VIBRATO_ON;
			EventMap[0x0D] = RARE_EVENT_VIBRATO_OFF;
			EventMap[0x0E] = RARE_EVENT_SLIDE_UP;
			EventMap[0x0F] = RARE_EVENT_SLIDE_DOWN;
			EventMap[0x10] = RARE_EVENT_VOL;
			EventMap[0x11] = RARE_EVENT_TEMPO;
			EventMap[0x12] = RARE_EVENT_TEMPO_ADD;
			EventMap[0x13] = RARE_EVENT_TRANSPOSE;
			EventMap[0x14] = RARE_EVENT_TRANSPOSE_ADD;
			EventMap[0x15] = RARE_EVENT_GLOBAL_TRANSPOSE;
			EventMap[0x16] = RARE_EVENT_VIBRATO_DELAY;
			break;
		case RARE_VER_SNAKE:
			RARE_STATUS_REST = 0x80;
			RARE_STATUS_NOTE_MIN = 0x81;
			RARE_STATUS_NOTE_MAX = 0xFF;
			RARE_STATUS_DRUM_NOTE_MIN = 0xC1;
			RARE_STATUS_DRUM_NOTE_MAX = 0xC8;
			EventMap[0x00] = RARE_EVENT_STOP;
			EventMap[0x01] = RARE_EVENT_JUMP;
			EventMap[0x02] = RARE_EVENT_WAVEFORM;
			EventMap[0x03] = RARE_EVENT_ENV;
			EventMap[0x04] = RARE_EVENT_CALL;
			EventMap[0x05] = RARE_EVENT_RETURN;
			EventMap[0x06] = RARE_EVENT_PAN_L;
			EventMap[0x07] = RARE_EVENT_PAN_R;
			EventMap[0x08] = RARE_EVENT_PAN_LR;
			EventMap[0x09] = RARE_EVENT_SWEEP;
			EventMap[0x0A] = RARE_EVENT_AUTO_LEN_ON;
			EventMap[0x0B] = RARE_EVENT_AUTO_LEN_OFF;
			EventMap[0x0C] = RARE_EVENT_VIBRATO_ON;
			EventMap[0x0D] = RARE_EVENT_VIBRATO_OFF;
			EventMap[0x0E] = RARE_EVENT_SLIDE_UP;
			EventMap[0x0F] = RARE_EVENT_SLIDE_DOWN;
			EventMap[0x10] = RARE_EVENT_VOL;
			EventMap[0x11] = RARE_EVENT_TEMPO;
			EventMap[0x12] = RARE_EVENT_TEMPO_ADD;
			EventMap[0x13] = RARE_EVENT_TRANSPOSE;
			EventMap[0x14] = RARE_EVENT_TRANSPOSE_ADD;
			EventMap[0x15] = RARE_EVENT_GLOBAL_TRANSPOSE;
			EventMap[0x16] = RARE_EVENT_VIBRATO_DELAY;
			EventMap[0x17] = RARE_EVENT_DUTY_LEN1;
			EventMap[0x18] = RARE_EVENT_DUTY_LEN2;
			EventMap[0x19] = RARE_EVENT_DUTY_LEN3;
			EventMap[0x1A] = RARE_EVENT_DUTY_LEN4;
			break;
		case RARE_VER_WWF:
			RARE_STATUS_REST = 0x80;
			RARE_STATUS_NOTE_MIN = 0x81;
			RARE_STATUS_NOTE_MAX = 0xFF;
			RARE_STATUS_DRUM_NOTE_MIN = 0xC1;
			RARE_STATUS_DRUM_NOTE_MAX = 0xC8;
			EventMap[0x00] = RARE_EVENT_STOP;
			EventMap[0x01] = RARE_EVENT_JUMP;
			EventMap[0x02] = RARE_EVENT_WAVEFORM;
			EventMap[0x03] = RARE_EVENT_ENV;
			EventMap[0x04] = RARE_EVENT_CALL;
			EventMap[0x05] = RARE_EVENT_RETURN;
			EventMap[0x06] = RARE_EVENT_PAN_L;
			EventMap[0x07] = RARE_EVENT_PAN_R;
			EventMap[0x08] = RARE_EVENT_PAN_LR;
			EventMap[0x09] = RARE_EVENT_SWEEP;
			EventMap[0x0A] = RARE_EVENT_AUTO_LEN_ON;
			EventMap[0x0B] = RARE_EVENT_AUTO_LEN_OFF;
			EventMap[0x0C] = RARE_EVENT_VIBRATO_ON;
			EventMap[0x0D] = RARE_EVENT_VIBRATO_OFF;
			EventMap[0x0E] = RARE_EVENT_SLIDE_UP;
			EventMap[0x0F] = RARE_EVENT_SLIDE_DOWN;
			EventMap[0x10] = RARE_EVENT_VOL;
			EventMap[0x11] = RARE_EVENT_TEMPO;
			EventMap[0x12] = RARE_EVENT_TEMPO_ADD;
			EventMap[0x13] = RARE_EVENT_TRANSPOSE;
			EventMap[0x14] = RARE_EVENT_TRANSPOSE_ADD;
			EventMap[0x15] = RARE_EVENT_GLOBAL_TRANSPOSE;
			EventMap[0x16] = RARE_EVENT_VIBRATO_DELAY;
			EventMap[0x17] = RARE_EVENT_NOTE_LEN4;
			EventMap[0x18] = RARE_EVENT_VOL4;
			EventMap[0x19] = RARE_EVENT_VOL8;
			EventMap[0x1A] = RARE_EVENT_VOL2;
			EventMap[0x1B] = RARE_EVENT_NOTE_LEN8;
			EventMap[0x1C] = RARE_EVENT_CALL1;
			EventMap[0x1D] = RARE_EVENT_CALL2;
			EventMap[0x1E] = RARE_EVENT_VIBRATO_TRILL;
			EventMap[0x1F] = RARE_EVENT_VOL7;
			EventMap[0x20] = RARE_EVENT_VOL3;
			break;
		case RARE_VER_BT1:
			RARE_STATUS_REST = 0x80;
			RARE_STATUS_NOTE_MIN = 0x81;
			RARE_STATUS_NOTE_MAX = 0xFF;
			RARE_STATUS_DRUM_NOTE_MIN = 0xC1;
			RARE_STATUS_DRUM_NOTE_MAX = 0xC8;
			RARE_STATUS_NEW_VOL_MIN = 0x37;
			RARE_STATUS_NEW_VOL_MAX = 0x45;
			EventMap[0x00] = RARE_EVENT_STOP;
			EventMap[0x01] = RARE_EVENT_JUMP;
			EventMap[0x02] = RARE_EVENT_WAVEFORM;
			EventMap[0x03] = RARE_EVENT_ENV;
			EventMap[0x04] = RARE_EVENT_CALL;
			EventMap[0x05] = RARE_EVENT_RETURN;
			EventMap[0x06] = RARE_EVENT_PAN_L;
			EventMap[0x07] = RARE_EVENT_PAN_R;
			EventMap[0x08] = RARE_EVENT_PAN_LR;
			EventMap[0x09] = RARE_EVENT_SWEEP;
			EventMap[0x0A] = RARE_EVENT_AUTO_LEN_ON;
			EventMap[0x0B] = RARE_EVENT_AUTO_LEN_OFF;
			EventMap[0x0C] = RARE_EVENT_VIBRATO_ON;
			EventMap[0x0D] = RARE_EVENT_VIBRATO_OFF;
			EventMap[0x0E] = RARE_EVENT_SLIDE_UP;
			EventMap[0x0F] = RARE_EVENT_SLIDE_DOWN;
			EventMap[0x10] = RARE_EVENT_VOL;
			EventMap[0x11] = RARE_EVENT_TEMPO;
			EventMap[0x12] = RARE_EVENT_TEMPO_ADD;
			EventMap[0x13] = RARE_EVENT_TRANSPOSE;
			EventMap[0x14] = RARE_EVENT_TRANSPOSE_ADD;
			EventMap[0x15] = RARE_EVENT_GLOBAL_TRANSPOSE;
			EventMap[0x16] = RARE_EVENT_VIBRATO_DELAY;
			EventMap[0x17] = RARE_EVENT_NOTE_LEN4;
			EventMap[0x18] = RARE_EVENT_NOTE_LEN8;
			EventMap[0x19] = RARE_EVENT_CALL1;
			EventMap[0x1A] = RARE_EVENT_CALL2;
			EventMap[0x1B] = RARE_EVENT_VIBRATO_TRILL;
			EventMap[0x1C] = RARE_EVENT_CALL3;
			EventMap[0x1D] = RARE_EVENT_CALL4;
			EventMap[0x1E] = RARE_EVENT_NOTE_LEN2;
			EventMap[0x1F] = RARE_EVENT_TRANSPOSE0;
			EventMap[0x20] = RARE_EVENT_TRANSPOSE7;
			EventMap[0x21] = RARE_EVENT_TRANSPOSE12;
			EventMap[0x22] = RARE_EVENT_CALL8;
			EventMap[0x23] = RARE_EVENT_NOTE_LEN12;
			EventMap[0x24] = RARE_EVENT_NOTE_LEN1;
			EventMap[0x25] = RARE_EVENT_NOTE_LEN3;
			EventMap[0x26] = RARE_EVENT_CALL16;
			EventMap[0x27] = RARE_EVENT_CALL13;
			EventMap[0x28] = RARE_EVENT_DUTY12;
			EventMap[0x29] = RARE_EVENT_CALL7;
			EventMap[0x2A] = RARE_EVENT_DUTY25;
			EventMap[0x2B] = RARE_EVENT_DUTY50;
			EventMap[0x2C] = RARE_EVENT_CALL6;
			EventMap[0x2D] = RARE_EVENT_DUTY75;
			EventMap[0x2E] = RARE_EVENT_VIBRATO_PRESET1;
			EventMap[0x2F] = RARE_EVENT_VIBRATO_PRESET2;
			EventMap[0x30] = RARE_EVENT_RETURN_AUTO_LEN_OFF;
			EventMap[0x31] = RARE_EVENT_RETURN_PAN_LR;
			for (j = RARE_STATUS_NEW_VOL_MIN; j <= RARE_STATUS_NEW_VOL_MAX; j++)
			{
				EventMap[j] = RARE_EVENT_NEW_VOL;
			}
			break;
		case RARE_VER_BJ:
			RARE_STATUS_REST = 0x80;
			RARE_STATUS_NOTE_MIN = 0x81;
			RARE_STATUS_NOTE_MAX = 0xFF;
			RARE_STATUS_DRUM_NOTE_MIN = 0xC1;
			RARE_STATUS_DRUM_NOTE_MAX = 0xC8;
			EventMap[0x00] = RARE_EVENT_STOP;
			EventMap[0x01] = RARE_EVENT_JUMP;
			EventMap[0x02] = RARE_EVENT_WAVEFORM;
			EventMap[0x03] = RARE_EVENT_ENV;
			EventMap[0x04] = RARE_EVENT_CALL;
			EventMap[0x05] = RARE_EVENT_RETURN;
			EventMap[0x06] = RARE_EVENT_PAN_L;
			EventMap[0x07] = RARE_EVENT_PAN_R;
			EventMap[0x08] = RARE_EVENT_PAN_LR;
			EventMap[0x09] = RARE_EVENT_SWEEP;
			EventMap[0x0A] = RARE_EVENT_AUTO_LEN_ON;
			EventMap[0x0B] = RARE_EVENT_AUTO_LEN_OFF;
			EventMap[0x0C] = RARE_EVENT_VIBRATO_ON;
			EventMap[0x0D] = RARE_EVENT_VIBRATO_OFF;
			EventMap[0x0E] = RARE_EVENT_SLIDE_UP;
			EventMap[0x0F] = RARE_EVENT_SLIDE_DOWN;
			EventMap[0x10] = RARE_EVENT_VOL;
			EventMap[0x11] = RARE_EVENT_TEMPO;
			EventMap[0x12] = RARE_EVENT_TEMPO_ADD;
			EventMap[0x13] = RARE_EVENT_TRANSPOSE;
			EventMap[0x14] = RARE_EVENT_TRANSPOSE_ADD;
			EventMap[0x15] = RARE_EVENT_GLOBAL_TRANSPOSE;
			EventMap[0x16] = RARE_EVENT_VIBRATO_DELAY;
			EventMap[0x17] = RARE_EVENT_NOTE_LEN4;
			EventMap[0x18] = RARE_EVENT_VOL4;
			EventMap[0x19] = RARE_EVENT_VOL8;
			EventMap[0x1A] = RARE_EVENT_VOL2;
			EventMap[0x1B] = RARE_EVENT_NOTE_LEN8;
			EventMap[0x1C] = RARE_EVENT_CALL1;
			EventMap[0x1D] = RARE_EVENT_CALL2;
			EventMap[0x1E] = RARE_EVENT_VIBRATO_TRILL;
			EventMap[0x1F] = RARE_EVENT_VOL7;
			EventMap[0x20] = RARE_EVENT_VOL5;
			EventMap[0x21] = RARE_EVENT_NOTE_LEN2;
			EventMap[0x22] = RARE_EVENT_VOL3;
			EventMap[0x23] = RARE_EVENT_VOL9;
			EventMap[0x24] = RARE_EVENT_NOTE_LEN1;
			break;
		case RARE_VER_BT2:
			RARE_STATUS_REST = 0x80;
			RARE_STATUS_NOTE_MIN = 0x81;
			RARE_STATUS_NOTE_MAX = 0xFF;
			RARE_STATUS_DRUM_NOTE_MIN = 0xC1;
			RARE_STATUS_DRUM_NOTE_MAX = 0xC8;
			EventMap[0x00] = RARE_EVENT_STOP;
			EventMap[0x01] = RARE_EVENT_JUMP;
			EventMap[0x02] = RARE_EVENT_WAVEFORM;
			EventMap[0x03] = RARE_EVENT_ENV;
			EventMap[0x04] = RARE_EVENT_CALL;
			EventMap[0x05] = RARE_EVENT_RETURN;
			EventMap[0x06] = RARE_EVENT_PAN_L;
			EventMap[0x07] = RARE_EVENT_PAN_R;
			EventMap[0x08] = RARE_EVENT_PAN_LR;
			EventMap[0x09] = RARE_EVENT_SWEEP;
			EventMap[0x0A] = RARE_EVENT_AUTO_LEN_ON;
			EventMap[0x0B] = RARE_EVENT_AUTO_LEN_OFF;
			EventMap[0x0C] = RARE_EVENT_VIBRATO_ON;
			EventMap[0x0D] = RARE_EVENT_VIBRATO_OFF;
			EventMap[0x0E] = RARE_EVENT_SLIDE_UP;
			EventMap[0x0F] = RARE_EVENT_SLIDE_DOWN;
			EventMap[0x10] = RARE_EVENT_VOL;
			EventMap[0x11] = RARE_EVENT_TEMPO;
			EventMap[0x12] = RARE_EVENT_TEMPO_ADD;
			EventMap[0x13] = RARE_EVENT_TRANSPOSE;
			EventMap[0x14] = RARE_EVENT_TRANSPOSE_ADD;
			EventMap[0x15] = RARE_EVENT_GLOBAL_TRANSPOSE;
			EventMap[0x16] = RARE_EVENT_VIBRATO_DELAY;
			EventMap[0x17] = RARE_EVENT_VOL4;
			EventMap[0x18] = RARE_EVENT_VOL2;
			EventMap[0x19] = RARE_EVENT_VOL1;
			EventMap[0x1A] = RARE_EVENT_VOL3;
			EventMap[0x1B] = RARE_EVENT_VOL5;
			EventMap[0x1C] = RARE_EVENT_VOL6;
			EventMap[0x1D] = RARE_EVENT_VOL7;
			EventMap[0x1E] = RARE_EVENT_VOL8;
			EventMap[0x1F] = RARE_EVENT_VOL9;
			EventMap[0x20] = RARE_EVENT_TRANSPOSE0;
			EventMap[0x21] = RARE_EVENT_TRANSPOSE12;
			EventMap[0x22] = RARE_EVENT_DUTY75_LEN32;
			EventMap[0x23] = RARE_EVENT_NOTE_LEN4;
			EventMap[0x24] = RARE_EVENT_VOL10;
			EventMap[0x25] = RARE_EVENT_VOL11;
			EventMap[0x26] = RARE_EVENT_CALL1;
			EventMap[0x27] = RARE_EVENT_CALL2;
			EventMap[0x28] = RARE_EVENT_CALL4;
			EventMap[0x29] = RARE_EVENT_CALL6;
			EventMap[0x2A] = RARE_EVENT_DUTY75_LEN48;
			EventMap[0x2B] = RARE_EVENT_NOTE_LEN2;
			EventMap[0x2C] = RARE_EVENT_NOTE_LEN1;
			EventMap[0x2D] = RARE_EVENT_CALL8;
			EventMap[0x2E] = RARE_EVENT_NOTE_LEN8;
			EventMap[0x2F] = RARE_EVENT_CALL16;
			EventMap[0x30] = RARE_EVENT_VOL12;
			EventMap[0x31] = RARE_EVENT_CALL3;
			EventMap[0x32] = RARE_EVENT_RETURN_AUTO_LEN_OFF;
			EventMap[0x33] = RARE_EVENT_DUTY12;
			EventMap[0x34] = RARE_EVENT_DUTY25;
			EventMap[0x35] = RARE_EVENT_DUTY50;
			EventMap[0x36] = RARE_EVENT_VOL_ALT_ON;
			EventMap[0x37] = RARE_EVENT_VOL_ALT_OFF;
			EventMap[0x38] = RARE_EVENT_NOTE_LEN6;
			EventMap[0x39] = RARE_EVENT_RETURN_RESET;
			EventMap[0x3A] = RARE_EVENT_VIBRATO_PRESET;
			EventMap[0x3B] = RARE_EVENT_JUMP_BACK;
			EventMap[0x3C] = RARE_EVENT_VOL_ALT5A;
			EventMap[0x3D] = RARE_EVENT_VOL_ALT48;
			break;
		case RARE_VER_BTDD:
			RARE_STATUS_REST = 0x80;
			RARE_STATUS_NOTE_MIN = 0x81;
			RARE_STATUS_NOTE_MAX = 0xFF;
			RARE_STATUS_DRUM_NOTE_MIN = 0xC1;
			RARE_STATUS_DRUM_NOTE_MAX = 0xC8;
			EventMap[0x00] = RARE_EVENT_STOP;
			EventMap[0x01] = RARE_EVENT_JUMP;
			EventMap[0x02] = RARE_EVENT_WAVEFORM;
			EventMap[0x03] = RARE_EVENT_ENV;
			EventMap[0x04] = RARE_EVENT_CALL;
			EventMap[0x05] = RARE_EVENT_RETURN;
			EventMap[0x06] = RARE_EVENT_PAN_L;
			EventMap[0x07] = RARE_EVENT_PAN_R;
			EventMap[0x08] = RARE_EVENT_PAN_LR;
			EventMap[0x09] = RARE_EVENT_SWEEP;
			EventMap[0x0A] = RARE_EVENT_AUTO_LEN_ON;
			EventMap[0x0B] = RARE_EVENT_AUTO_LEN_OFF;
			EventMap[0x0C] = RARE_EVENT_VIBRATO_ON;
			EventMap[0x0D] = RARE_EVENT_VIBRATO_OFF;
			EventMap[0x0E] = RARE_EVENT_SLIDE_UP;
			EventMap[0x0F] = RARE_EVENT_SLIDE_DOWN;
			EventMap[0x10] = RARE_EVENT_VOL;
			EventMap[0x11] = RARE_EVENT_TEMPO;
			EventMap[0x12] = RARE_EVENT_TEMPO_ADD;
			EventMap[0x13] = RARE_EVENT_TRANSPOSE;
			EventMap[0x14] = RARE_EVENT_TRANSPOSE_ADD;
			EventMap[0x15] = RARE_EVENT_GLOBAL_TRANSPOSE;
			EventMap[0x16] = RARE_EVENT_VIBRATO_DELAY;
			EventMap[0x17] = RARE_EVENT_VOL4;
			EventMap[0x18] = RARE_EVENT_VOL2;
			EventMap[0x19] = RARE_EVENT_VOL1;
			EventMap[0x1A] = RARE_EVENT_VOL3;
			EventMap[0x1B] = RARE_EVENT_VOL5;
			EventMap[0x1C] = RARE_EVENT_VOL6;
			EventMap[0x1D] = RARE_EVENT_VOL7;
			EventMap[0x1E] = RARE_EVENT_VOL8;
			EventMap[0x1F] = RARE_EVENT_VOL9;
			EventMap[0x20] = RARE_EVENT_TRANSPOSE0;
			EventMap[0x21] = RARE_EVENT_TRANSPOSE12;
			EventMap[0x22] = RARE_EVENT_DUTY75_LEN32;
			EventMap[0x23] = RARE_EVENT_NOTE_LEN4;
			EventMap[0x24] = RARE_EVENT_VOL10;
			EventMap[0x25] = RARE_EVENT_VOL11;
			EventMap[0x26] = RARE_EVENT_CALL1;
			EventMap[0x27] = RARE_EVENT_CALL2;
			EventMap[0x28] = RARE_EVENT_CALL4;
			EventMap[0x29] = RARE_EVENT_CALL6;
			EventMap[0x2A] = RARE_EVENT_DUTY75_LEN48;
			EventMap[0x2B] = RARE_EVENT_NOTE_LEN2;
			EventMap[0x2C] = RARE_EVENT_NOTE_LEN1;
			EventMap[0x2D] = RARE_EVENT_CALL8;
			EventMap[0x2E] = RARE_EVENT_NOTE_LEN8;
			EventMap[0x2F] = RARE_EVENT_CALL16;
			EventMap[0x30] = RARE_EVENT_VOL12;
			EventMap[0x31] = RARE_EVENT_CALL3;
			EventMap[0x32] = RARE_EVENT_RETURN_AUTO_LEN_OFF;
			EventMap[0x33] = RARE_EVENT_DUTY12;
			EventMap[0x34] = RARE_EVENT_DUTY25;
			EventMap[0x35] = RARE_EVENT_DUTY50;
			EventMap[0x36] = RARE_EVENT_VOL_ALT_ON;
			EventMap[0x37] = RARE_EVENT_VOL_ALT_OFF;
			EventMap[0x38] = RARE_EVENT_NOTE_LEN6;
			EventMap[0x39] = RARE_EVENT_RETURN_RESET;
			EventMap[0x3A] = RARE_EVENT_VIBRATO_PRESET;
			EventMap[0x3B] = RARE_EVENT_JUMP_BACK;
			EventMap[0x3C] = RARE_EVENT_VOL_ALT5A;
			EventMap[0x3D] = RARE_EVENT_VOL_ALT48;
			EventMap[0x3E] = RARE_EVENT_RETURN_PAN_LR;
			EventMap[0x3F] = RARE_EVENT_ENV2;
			EventMap[0x40] = RARE_EVENT_DUTY;
			EventMap[0x41] = RARE_EVENT_VOL14;
			EventMap[0x42] = RARE_EVENT_DUTY75_LEN16;
			EventMap[0x43] = RARE_EVENT_RESET;
			EventMap[0x44] = RARE_EVENT_REPEAT_NOTE;
			EventMap[0x45] = RARE_EVENT_TRANSPOSE2;
			break;
		case RARE_VER_MAX:
			RARE_STATUS_REST = 0x80;
			RARE_STATUS_NOTE_MIN = 0x81;
			RARE_STATUS_NOTE_MAX = 0xFF;
			RARE_STATUS_DRUM_NOTE_MIN = 0xC1;
			RARE_STATUS_DRUM_NOTE_MAX = 0xC8;
			EventMap[0x00] = RARE_EVENT_STOP;
			EventMap[0x01] = RARE_EVENT_JUMP;
			EventMap[0x02] = RARE_EVENT_WAVEFORM;
			EventMap[0x03] = RARE_EVENT_ENV;
			EventMap[0x04] = RARE_EVENT_CALL;
			EventMap[0x05] = RARE_EVENT_RETURN;
			EventMap[0x06] = RARE_EVENT_PAN_L;
			EventMap[0x07] = RARE_EVENT_PAN_R;
			EventMap[0x08] = RARE_EVENT_PAN_LR;
			EventMap[0x09] = RARE_EVENT_SWEEP;
			EventMap[0x0A] = RARE_EVENT_AUTO_LEN_ON;
			EventMap[0x0B] = RARE_EVENT_AUTO_LEN_OFF;
			EventMap[0x0C] = RARE_EVENT_VIBRATO_ON;
			EventMap[0x0D] = RARE_EVENT_VIBRATO_OFF;
			EventMap[0x0E] = RARE_EVENT_SLIDE_UP;
			EventMap[0x0F] = RARE_EVENT_SLIDE_DOWN;
			EventMap[0x10] = RARE_EVENT_VOL;
			EventMap[0x11] = RARE_EVENT_TEMPO;
			EventMap[0x12] = RARE_EVENT_TEMPO_ADD;
			EventMap[0x13] = RARE_EVENT_TRANSPOSE;
			EventMap[0x14] = RARE_EVENT_TRANSPOSE_ADD;
			EventMap[0x15] = RARE_EVENT_GLOBAL_TRANSPOSE;
			EventMap[0x16] = RARE_EVENT_VIBRATO_DELAY;
			EventMap[0x17] = RARE_EVENT_VOL4;
			EventMap[0x18] = RARE_EVENT_VOL6;
			EventMap[0x19] = RARE_EVENT_VOL3;
			EventMap[0x1A] = RARE_EVENT_VOL8;
			EventMap[0x1B] = RARE_EVENT_VOL7;
			EventMap[0x1C] = RARE_EVENT_VOL2;
			EventMap[0x1D] = RARE_EVENT_CALL1;
			EventMap[0x1E] = RARE_EVENT_CALL2;
			EventMap[0x1F] = RARE_EVENT_CALL3;
			EventMap[0x20] = RARE_EVENT_CALL4;
			EventMap[0x21] = RARE_EVENT_CALL8;
			EventMap[0x22] = RARE_EVENT_CALL6;
			EventMap[0x23] = RARE_EVENT_CALL7;
			EventMap[0x24] = RARE_EVENT_CALL5;
			EventMap[0x25] = RARE_EVENT_DUTY12;
			EventMap[0x26] = RARE_EVENT_DUTY25;
			EventMap[0x27] = RARE_EVENT_DUTY_ENV40;
			EventMap[0x28] = RARE_EVENT_DUTY50;
			EventMap[0x29] = RARE_EVENT_DUTY12;
			EventMap[0x2A] = RARE_EVENT_RETURN_AUTO_LEN_OFF;
			EventMap[0x2B] = RARE_EVENT_VOL_ALT_ON;
			EventMap[0x2C] = RARE_EVENT_VOL_ALT_OFF;
			EventMap[0x2D] = RARE_EVENT_RETURN_RESET;
			EventMap[0x2E] = RARE_EVENT_VOL9;
			break;
		case RARE_VER_DKL1:
			RARE_STATUS_DICT1_NOTE_MIN = 0x50;
			RARE_STATUS_DICT1_NOTE_MAX = 0x7F;
			RARE_STATUS_REST = 0x80;
			RARE_STATUS_NOTE_MIN = 0x81;
			RARE_STATUS_NOTE_MAX = 0xCF;
			RARE_STATUS_PERIOD0_MIN = 0xBD;
			RARE_STATUS_PERIOD0_MAX = 0xC0;
			RARE_STATUS_DRUM_NOTE_MIN = 0xC1;
			RARE_STATUS_DRUM_NOTE_MAX = 0xC8;
			RARE_STATUS_DICT2_NOTE_MIN = 0xD0;
			RARE_STATUS_DICT2_NOTE_MAX = 0xFF;
			EventMap[0x00] = RARE_EVENT_STOP;
			EventMap[0x01] = RARE_EVENT_JUMP;
			EventMap[0x02] = RARE_EVENT_JUMP_BACK;
			EventMap[0x03] = RARE_EVENT_ENV;
			EventMap[0x04] = RARE_EVENT_CALL;
			EventMap[0x05] = RARE_EVENT_CALL1;
			EventMap[0x06] = RARE_EVENT_CALL2;
			EventMap[0x07] = RARE_EVENT_CALL3;
			EventMap[0x08] = RARE_EVENT_CALL4;
			EventMap[0x09] = RARE_EVENT_CALL6;
			EventMap[0x0A] = RARE_EVENT_CALL8;
			EventMap[0x0B] = RARE_EVENT_CALL16;
			EventMap[0x0C] = RARE_EVENT_RETURN;
			EventMap[0x0D] = RARE_EVENT_AUTO_LEN_ON;
			EventMap[0x0E] = RARE_EVENT_NOTE_LEN1;
			EventMap[0x0F] = RARE_EVENT_NOTE_LEN2;
			EventMap[0x10] = RARE_EVENT_NOTE_LEN4;
			EventMap[0x11] = RARE_EVENT_NOTE_LEN6;
			EventMap[0x12] = RARE_EVENT_NOTE_LEN8;
			EventMap[0x13] = RARE_EVENT_AUTO_LEN_OFF;
			EventMap[0x14] = RARE_EVENT_VIBRATO_ON;
			EventMap[0x15] = RARE_EVENT_VIBRATO_OFF;
			EventMap[0x16] = RARE_EVENT_TRANSPOSE0;
			EventMap[0x17] = RARE_EVENT_TRANSPOSE12;
			EventMap[0x18] = RARE_EVENT_TRANSPOSE;
			EventMap[0x19] = RARE_EVENT_TRANSPOSE_ADD;
			EventMap[0x1A] = RARE_EVENT_TRANSPOSE_ADD2;
			EventMap[0x1B] = RARE_EVENT_TRANSPOSE_SUB2;
			EventMap[0x1C] = RARE_EVENT_TRANSPOSE_ADD5;
			EventMap[0x1D] = RARE_EVENT_TRANSPOSE_SUB5;
			EventMap[0x1E] = RARE_EVENT_VIBRATO_DELAY;
			EventMap[0x1F] = RARE_EVENT_VOL1;
			EventMap[0x20] = RARE_EVENT_VOL2;
			EventMap[0x21] = RARE_EVENT_VOL3;
			EventMap[0x22] = RARE_EVENT_VOL4;
			EventMap[0x23] = RARE_EVENT_VOL5;
			EventMap[0x24] = RARE_EVENT_VOL6;
			EventMap[0x25] = RARE_EVENT_VOL7;
			EventMap[0x26] = RARE_EVENT_DUTY12;
			EventMap[0x27] = RARE_EVENT_DUTY25;
			EventMap[0x28] = RARE_EVENT_DUTY50;
			EventMap[0x29] = RARE_EVENT_ENV_DUTY;
			EventMap[0x2A] = RARE_EVENT_CALL_ALTA;
			EventMap[0x2B] = RARE_EVENT_RETURN_AUTO_LEN_OFF;
			EventMap[0x2C] = RARE_EVENT_WAVEFORM;
			EventMap[0x2D] = RARE_EVENT_ENV2;
			EventMap[0x2E] = RARE_EVENT_ENV23;
			EventMap[0x2F] = RARE_EVENT_ENV51;
			EventMap[0x30] = RARE_EVENT_ENV71;
			EventMap[0x31] = RARE_EVENT_ENV61;
			EventMap[0x32] = RARE_EVENT_ENV37;
			EventMap[0x33] = RARE_EVENT_ENV38;
			EventMap[0x34] = RARE_EVENT_ENV53;
			EventMap[0x35] = RARE_EVENT_ENV67;
			EventMap[0x36] = RARE_EVENT_ENVA1;
			EventMap[0x37] = RARE_EVENT_ENV58;
			EventMap[0x38] = RARE_EVENT_ENV68;
			EventMap[0x39] = RARE_EVENT_ENV32;
			EventMap[0x3A] = RARE_EVENT_ENV33;
			EventMap[0x3B] = RARE_EVENT_ENV22;
			EventMap[0x3C] = RARE_EVENT_DUTY;
			EventMap[0x3D] = RARE_EVENT_RETURN_ALTA;
			EventMap[0x3E] = RARE_EVENT_REPEATA_START;
			EventMap[0x3F] = RARE_EVENT_REPEATA_START2;
			EventMap[0x40] = RARE_EVENT_REPEATA_START3;
			EventMap[0x41] = RARE_EVENT_REPEATA_START4;
			EventMap[0x42] = RARE_EVENT_REPEATA_END;
			EventMap[0x43] = RARE_EVENT_RETURN_TRANSPOSE0;
			EventMap[0x44] = RARE_EVENT_CALL_ALTB;
			EventMap[0x45] = RARE_EVENT_RETURN_ALTB;
			EventMap[0x46] = RARE_EVENT_RETURN_ALTB_AUTO_LEN_OFF;
			EventMap[0x47] = RARE_EVENT_RETURN_ALTB_TRANSPOSE0;
			EventMap[0x48] = RARE_EVENT_DUTY_ENV40;
			break;
		case RARE_VER_DKL2:
		case RARE_VER_PD:
		case RARE_VER_DKC:
			RARE_STATUS_REST = 0x80;
			RARE_STATUS_NOTE_MIN = 0x81;
			RARE_STATUS_NOTE_MAX = 0xFF;
			RARE_STATUS_DRUM_NOTE_MIN = 0xC1;
			RARE_STATUS_DRUM_NOTE_MAX = 0xC8;
			EventMap[0x00] = RARE_EVENT_STOP;
			EventMap[0x01] = RARE_EVENT_JUMP;
			EventMap[0x02] = RARE_EVENT_JUMP_BACK;
			EventMap[0x03] = RARE_EVENT_ENV;
			EventMap[0x04] = RARE_EVENT_CALL;
			EventMap[0x05] = RARE_EVENT_RETURN;
			EventMap[0x06] = RARE_EVENT_PAN_L;
			EventMap[0x07] = RARE_EVENT_PAN_R;
			EventMap[0x08] = RARE_EVENT_PAN_LR;
			EventMap[0x09] = RARE_EVENT_SWEEP;
			EventMap[0x0A] = RARE_EVENT_AUTO_LEN_ON;
			EventMap[0x0B] = RARE_EVENT_AUTO_LEN_OFF;
			EventMap[0x0C] = RARE_EVENT_VIBRATO_ON;
			EventMap[0x0D] = RARE_EVENT_VIBRATO_OFF;
			EventMap[0x0E] = RARE_EVENT_SLIDE_UP;
			EventMap[0x0F] = RARE_EVENT_SLIDE_DOWN;
			EventMap[0x10] = RARE_EVENT_SHORT_SLIDE;
			EventMap[0x11] = RARE_EVENT_TEMPO;
			EventMap[0x12] = RARE_EVENT_TEMPO_ADD;
			EventMap[0x13] = RARE_EVENT_TRANSPOSE;
			EventMap[0x14] = RARE_EVENT_TRANSPOSE_ADD;
			EventMap[0x15] = RARE_EVENT_GLOBAL_TRANSPOSE;
			EventMap[0x16] = RARE_EVENT_VIBRATO_DELAY;
			EventMap[0x17] = RARE_EVENT_VOL1;
			EventMap[0x18] = RARE_EVENT_VOL2;
			EventMap[0x19] = RARE_EVENT_VOL3;
			EventMap[0x1A] = RARE_EVENT_VOL4;
			EventMap[0x1B] = RARE_EVENT_VOL5;
			EventMap[0x1C] = RARE_EVENT_VOL6;
			EventMap[0x1D] = RARE_EVENT_VOL7;
			EventMap[0x1E] = RARE_EVENT_VOL8;
			EventMap[0x1F] = RARE_EVENT_VOL9;
			EventMap[0x20] = RARE_EVENT_VOL10;
			EventMap[0x21] = RARE_EVENT_VOL11;
			EventMap[0x22] = RARE_EVENT_VOL12;
			EventMap[0x23] = RARE_EVENT_VOL13;
			EventMap[0x24] = RARE_EVENT_VOL14;
			EventMap[0x25] = RARE_EVENT_VOL15;
			EventMap[0x26] = RARE_EVENT_CALL1;
			EventMap[0x27] = RARE_EVENT_CALL2;
			EventMap[0x28] = RARE_EVENT_CALL4;
			EventMap[0x29] = RARE_EVENT_CALL6;
			EventMap[0x2A] = RARE_EVENT_DUTY_ENV;
			EventMap[0x2B] = RARE_EVENT_NOTE_LEN2;
			EventMap[0x2C] = RARE_EVENT_NOTE_LEN1;
			EventMap[0x2D] = RARE_EVENT_CALL8;
			EventMap[0x2E] = RARE_EVENT_NOTE_LEN8;
			EventMap[0x2F] = RARE_EVENT_CALL16;
			EventMap[0x30] = RARE_EVENT_NOP;
			EventMap[0x31] = RARE_EVENT_CALL3;
			EventMap[0x32] = RARE_EVENT_RETURN_AUTO_LEN_OFF;
			EventMap[0x33] = RARE_EVENT_DUTY12;
			EventMap[0x34] = RARE_EVENT_DUTY50;
			EventMap[0x35] = RARE_EVENT_DUTY75;
			EventMap[0x36] = RARE_EVENT_VOL_ALT_ON;
			EventMap[0x37] = RARE_EVENT_VOL_ALT_OFF;
			EventMap[0x38] = RARE_EVENT_NOTE_LEN6;
			EventMap[0x39] = RARE_EVENT_RETURN_RESET;
			EventMap[0x3A] = RARE_EVENT_REPEATA_END;
			EventMap[0x3B] = RARE_EVENT_WAVEFORM;
			EventMap[0x3C] = RARE_EVENT_VOL_ALT5A;
			EventMap[0x3D] = RARE_EVENT_VOL_ALT48;
			EventMap[0x3E] = RARE_EVENT_RETURN_PAN_LR;
			EventMap[0x3F] = RARE_EVENT_ENV2;
			EventMap[0x40] = RARE_EVENT_DUTY;
			EventMap[0x41] = RARE_EVENT_NOTE_LEN4;
			EventMap[0x42] = RARE_EVENT_NOP;
			EventMap[0x43] = RARE_EVENT_RESET;
			EventMap[0x44] = RARE_EVENT_REPEAT_NOTE;
			EventMap[0x45] = RARE_EVENT_TRANSPOSE2;
			EventMap[0x46] = RARE_EVENT_REPEATB_START;
			EventMap[0x47] = RARE_EVENT_REPEATB_END;
			EventMap[0x48] = RARE_EVENT_RETURN_TRANSPOSE0;
			EventMap[0x49] = RARE_EVENT_CALL_ALTA;
			EventMap[0x4A] = RARE_EVENT_RETURN_ALTA;
			EventMap[0x4B] = RARE_EVENT_RETURN_ALTA_AUTO_LEN_OFF;
			EventMap[0x4C] = RARE_EVENT_RETURN_ALTA_RESET;
			EventMap[0x4D] = RARE_EVENT_RETURN_ALTA_PAN_LR;
			EventMap[0x4E] = RARE_EVENT_RETURN_ALTA_TRANSPOSE0;
			EventMap[0x4F] = RARE_EVENT_TRANSPOSE0;
			EventMap[0x50] = RARE_EVENT_TRANSPOSE12;
			EventMap[0x51] = RARE_EVENT_REPEATA_START;
			break;
		case RARE_VER_CROC:
			RARE_STATUS_REST = 0x80;
			RARE_STATUS_NOTE_MIN = 0x81;
			RARE_STATUS_NOTE_MAX = 0xFF;
			RARE_STATUS_DRUM_NOTE_MIN = 0xC1;
			RARE_STATUS_DRUM_NOTE_MAX = 0xC8;
			EventMap[0x00] = RARE_EVENT_STOP;
			EventMap[0x01] = RARE_EVENT_JUMP;
			EventMap[0x02] = RARE_EVENT_JUMP_BACK;
			EventMap[0x03] = RARE_EVENT_DUTY_ENV;
			EventMap[0x04] = RARE_EVENT_DUTY_ENV;
			EventMap[0x05] = RARE_EVENT_WAVEFORM;
			EventMap[0x06] = RARE_EVENT_CALL;
			EventMap[0x07] = RARE_EVENT_RETURN;
			EventMap[0x08] = RARE_EVENT_TIE_ON;
			EventMap[0x09] = RARE_EVENT_TIE_OFF;
			EventMap[0x0A] = RARE_EVENT_ENV2;
			EventMap[0x0B] = RARE_EVENT_DUTY;
			EventMap[0x0C] = RARE_EVENT_DUTY;
			EventMap[0x0D] = RARE_EVENT_AUTO_LEN_ON;
			EventMap[0x0E] = RARE_EVENT_VIBRATO_ON;
			EventMap[0x0F] = RARE_EVENT_VIBRATO_OFF;
			EventMap[0x10] = RARE_EVENT_SLIDE_UP;
			EventMap[0x11] = RARE_EVENT_SHORT_SLIDE;
			EventMap[0x12] = RARE_EVENT_TEMPO;
			EventMap[0x13] = RARE_EVENT_TRANSPOSE;
			EventMap[0x14] = RARE_EVENT_VIBRATO_DELAY;
			EventMap[0x15] = RARE_EVENT_DUTY12;
			EventMap[0x16] = RARE_EVENT_DUTY25;
			EventMap[0x17] = RARE_EVENT_DUTY50;
			EventMap[0x18] = RARE_EVENT_VOL0;
			EventMap[0x19] = RARE_EVENT_VOL1;
			EventMap[0x1A] = RARE_EVENT_VOL2;
			EventMap[0x1B] = RARE_EVENT_VOL3;
			EventMap[0x1C] = RARE_EVENT_VOL4;
			EventMap[0x1D] = RARE_EVENT_VOL5;
			EventMap[0x1E] = RARE_EVENT_VOL6;
			EventMap[0x1F] = RARE_EVENT_VOL7;
			EventMap[0x20] = RARE_EVENT_VOL8;
			EventMap[0x21] = RARE_EVENT_VOL9;
			EventMap[0x22] = RARE_EVENT_VOL10;
			EventMap[0x23] = RARE_EVENT_VOL11;
			EventMap[0x24] = RARE_EVENT_VOL12;
			EventMap[0x25] = RARE_EVENT_VOL13;
			EventMap[0x26] = RARE_EVENT_VOL14;
			EventMap[0x27] = RARE_EVENT_VOL15;
			EventMap[0x28] = RARE_EVENT_AUTO_LEN_OFF;
			EventMap[0x29] = RARE_EVENT_NOTE_LEN1;
			EventMap[0x2A] = RARE_EVENT_NOTE_LEN2;
			EventMap[0x2B] = RARE_EVENT_NOTE_LEN3;
			EventMap[0x2C] = RARE_EVENT_NOTE_LEN4;
			EventMap[0x2D] = RARE_EVENT_NOTE_LEN5;
			EventMap[0x2E] = RARE_EVENT_NOTE_LEN6;
			EventMap[0x2F] = RARE_EVENT_NOTE_LEN7;
			EventMap[0x30] = RARE_EVENT_NOTE_LEN8;
			EventMap[0x31] = RARE_EVENT_CALL1;
			EventMap[0x32] = RARE_EVENT_CALL2;
			EventMap[0x33] = RARE_EVENT_CALL3;
			EventMap[0x34] = RARE_EVENT_CALL4;
			EventMap[0x35] = RARE_EVENT_CALL5;
			EventMap[0x36] = RARE_EVENT_CALL6;
			EventMap[0x37] = RARE_EVENT_CALL8;
			EventMap[0x38] = RARE_EVENT_CALL16;
			break;
		}

		/*Pass 0 plays each channel up to its loop to find the song length.
		  Pass 1 plays the whole song length to gather the global transpose commands, which change the other channels too.
		  Pass 2 writes the MIDI, with looping channels repeated until the longest channel reaches its loop.*/
		ctrlStartPos = ctrlMidPos;
		startTempo = tempo;
		startSongTempo = songTempo;

		gtCount = 0;
		for (pass = 0; pass < 3; pass++)
		{
			if (pass == 2)
			{
				/*Sort the global transpose commands by time, then by channel (the driver runs channel 1 first)*/
				for (j = 1; j < gtCount; j++)
				{
					k = j;
					gtSwap = 1;
					while (k > 0 && gtSwap == 1)
					{
						gtSwap = 0;
						if (gtTime[k - 1] > gtTime[k] || (gtTime[k - 1] == gtTime[k] && gtChan[k - 1] > gtChan[k]))
						{
							gtTemp = gtTime[k]; gtTime[k] = gtTime[k - 1]; gtTime[k - 1] = gtTemp;
							gtTempChan = gtChan[k]; gtChan[k] = gtChan[k - 1]; gtChan[k - 1] = gtTempChan;
							gtTempVal = gtVal[k]; gtVal[k] = gtVal[k - 1]; gtVal[k - 1] = gtTempVal;
							gtSwap = 1;
							k--;
						}
					}
				}
			}

			if (pass >= 1)
			{
				/*The song length is the longest channel up to its loop point (or end)*/
				songLen = 0;
				for (j = 0; j < trackCnt; j++)
				{
					if (trackEndTime[j] > songLen)
					{
						songLen = trackEndTime[j];
					}
				}

				/*Discard everything written in the previous pass*/
				for (j = 0; j < midLength; j++)
				{
					midData[j] = 0;
				}
				for (j = ctrlStartPos + 1; j < midLength; j++)
				{
					ctrlMidData[j] = 0;
				}
				midPos = 0;
				ctrlMidPos = ctrlStartPos;
				tempo = startTempo;
				songTempo = startSongTempo;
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
				inMacro = 0;
				volVal = 0xF0;
				inMacro = 0;
				defaultLen = 1;
				autoLen = 0;
				autoLenVal = 5;
				gate = 0;
				transpose = 0;
				/*The data always sets a volume before the first note; until then use full volume*/
				if (curTrack == 2)
				{
					volSet = 2;
				}
				else
				{
					volSet = 15;
				}
				lastMidiVol = -1;
				altVol = 0;
				altOn = 0;
				transpose2 = 0;
				repeatNoteTimes = 0;
				repPlaying = 0;
				pitchBend = 0;
				loopACount = 0;
				loopAPtr = 0;
				loopBCount = 0;
				loopBPtr = 0;
				jsubRet = 0;
				jsub2Ret = 0;
				inJsub = 0;
				tieOn = 0;
				tieFirst = 0;
				tieNote = -1;
				for (j = 0; j < gtCount; j++)
				{
					gtDone[j] = 0;
				}
				if (pass == 0)
				{
					trackLoops[curTrack] = 0;
					trackEndTime[curTrack] = 0;
					trackLoopJump[curTrack] = -1;
					for (j = 0; j < 0x10000; j++)
					{
						visitTime[j] = -1;
					}
				}
				for (j = 0; j < 5; j++)
				{
					repeats[j][0] = 0;
					repeats[j][1] = 1;
				}

				for (j = 0; j < 9; j++)
				{
					macros[j][0] = 0;
					macros[j][1] = 0;
					macros[j][2] = 0;
				}

				/*Add track header*/
				valSize = RAREWriteDeltaTime(midData, midPos, 0);
				midPos += valSize;
				WriteBE16(&midData[midPos], 0xFF03);
				midPos += 2;
				Write8B(&midData[midPos], strlen(TRK_NAMES[curTrack]));
				midPos++;
				sprintf((char*)&midData[midPos], TRK_NAMES[curTrack]);
				midPos += strlen(TRK_NAMES[curTrack]);

				/*This channel's memory (its own ROM bank in Perfect Dark and the Mickey games)*/
				songData = songDataCh[curTrack];

				seqPos = songPtrs[curTrack];
				seqEnd = 0;
				cmdCount = 0;

				if (songPtrs[curTrack] == 0x0000)
				{
					seqEnd = 1;
				}

				else if (base == 0x4000 && songPtrs[curTrack] >= (bankSize * 2))
				{
					seqEnd = 1;
				}

				while (seqEnd == 0 && midPos < (midLength - 0x100) && masterDelay < 400000 && cmdCount < 1000000)
				{
					cmdCount++;
					/*A looping channel stops once it has filled the length of the song*/
					if (pass >= 1 && trackLoops[curTrack] == 1 && masterDelay >= songLen)
					{
						seqEnd = 1;
						break;
					}

					/*Remember when each position of the main stream (outside calls) was first played*/
					if (pass == 0 && inMacro == 0 && inJsub == 0 && seqPos < 0x10000 && visitTime[seqPos] == -1)
					{
						visitTime[seqPos] = masterDelay;
					}

					/*Apply the global transposes made by the other channels up to this point*/
					if (pass == 2)
					{
						for (j = 0; j < gtCount; j++)
						{
							if (gtDone[j] == 0 && gtChan[j] != curTrack && (gtTime[j] < (long)masterDelay || (gtTime[j] == (long)masterDelay && gtChan[j] < curTrack)))
							{
								transpose = gtVal[j];
								gtDone[j] = 1;
							}
						}
					}

					command[0] = songData[seqPos];
					command[1] = songData[seqPos + 1];
					command[2] = songData[seqPos + 2];
					command[3] = songData[seqPos + 3];

					/*Donkey Kong Land's dictionary notes: one byte selects a (length, note) pair*/
					dictNote = 0;
					if (drvVers == RARE_VER_DKL1)
					{
						if (command[0] >= RARE_STATUS_DICT2_NOTE_MIN && command[0] <= RARE_STATUS_DICT2_NOTE_MAX)
						{
							dictNote = 1;
							dictLen = DKL1NoteVals1[command[0] - RARE_STATUS_DICT2_NOTE_MIN][0];
							command[0] = DKL1NoteVals1[command[0] - RARE_STATUS_DICT2_NOTE_MIN][1];
						}
						else if (command[0] >= RARE_STATUS_DICT1_NOTE_MIN && command[0] <= RARE_STATUS_DICT1_NOTE_MAX)
						{
							dictNote = 1;
							dictLen = DKL1NoteVals2[command[0] - RARE_STATUS_DICT1_NOTE_MIN][0];
							command[0] = DKL1NoteVals2[command[0] - RARE_STATUS_DICT1_NOTE_MIN][1];
						}
					}

					/*While a note is being repeated, the driver plays it in place of reading a byte
					  (a length byte is still read if there is no fixed length)*/
					repPlaying = 0;
					if (repeatNoteTimes > 0)
					{
						repeatNoteTimes--;
						repPlaying = 1;
						command[0] = repeatNote;
						command[1] = songData[seqPos];
					}

					if (command[0] == RARE_STATUS_REST)
					{
						if (autoLen != 1 && dictNote == 0)
						{
							curNoteLen = command[1] * 8;
							seqPos++;
						}
						if (altOn == 1 && (drvVers == RARE_VER_BTDD || drvVers == RARE_VER_DKL2 || drvVers == RARE_VER_PD || drvVers == RARE_VER_DKC))
						{
							altVol = ((altVol << 4) | (altVol >> 4)) & 0xFF;
							volSet = altVol >> 4;
						}

						noteLen = curNoteLen;
						if (dictNote == 1)
						{
							noteLen = dictLen * 8;
						}
						/*Cut the last rest of a looping channel at the end of the song*/
						if (pass >= 1 && trackLoops[curTrack] == 1 && (masterDelay + noteLen) > songLen)
						{
							noteLen = songLen - masterDelay;
						}
						curDelay += noteLen;
						ctrlDelay += noteLen;
						masterDelay += noteLen;
						seqPos++;
					}

					else if (command[0] >= RARE_STATUS_NOTE_MIN && command[0] <= RARE_STATUS_NOTE_MAX)
					{
						if (pitchBend == 1)
						{
							tempPos = RAREWriteDeltaTime(midData, midPos, 0);
							midPos += tempPos;
							if (curTrack != 3)
							{
								Write8B(&midData[midPos], (0xE0 | curTrack));
							}
							else
							{
								Write8B(&midData[midPos], 0xE9);
							}
							Write8B(&midData[midPos + 1], 0);
							Write8B(&midData[midPos + 2], 0x40);
							midPos += 3;
							pitchBend = 0;
							firstNote = 1;
						}
						if (autoLen != 1 && dictNote == 0)
						{
							curNoteLen = command[1] * 8;
							seqPos++;
						}
						curNote = command[0] - RARE_STATUS_NOTE_MIN;

						if (curTrack < 3)
						{
							curNote += transpose;
							curNote += transpose2;
							curNote += 24;

							if (curTrack != 2)
							{
								curNote += 12;
							}

							if (command[0] >= RARE_STATUS_DRUM_NOTE_MAX)
							{
								curNote = 0;
							}
						}
						else
						{
							if (command[0] >= RARE_STATUS_DRUM_NOTE_MIN)
							{
								curNote = command[0] - RARE_STATUS_DRUM_NOTE_MIN + 36;
							}
						}

						/*Keep the note in the MIDI range (a negative transposition would wrap around)*/
						if ((int)curNote < 0)
						{
							curNote = 0;
						}
						else if (curNote > 127)
						{
							curNote = 127;
						}

						/*Volume alternation: the nibbles are swapped at each note and the new high nibble is the volume*/
						if (altOn == 1)
						{
							altVol = ((altVol << 4) | (altVol >> 4)) & 0xFF;
							volSet = altVol >> 4;
						}

						noteLen = curNoteLen;
						if (dictNote == 1)
						{
							noteLen = dictLen * 8;
						}
						/*Cut the last note of a looping channel at the end of the song*/
						if (pass >= 1 && trackLoops[curTrack] == 1 && (masterDelay + noteLen) > songLen)
						{
							noteLen = songLen - masterDelay;
						}

						/*Change the MIDI volume if the driver's volume has changed since the last note*/
						midiVol = RAREGetMidiVol(curTrack, volSet);
						if (midiVol != lastMidiVol)
						{
							midPos = RAREWriteVolEvent(midData, midPos, midiVol, curDelay, curTrack);
							curDelay = 0;
							lastMidiVol = midiVol;
						}

						/*Croc's legato: notes after the first one are not retriggered. A legato note of the same pitch
						  right after the previous one is tied to it (its note-off is moved later)*/
						if (tieOn == 1 && tieFirst == 0 && (int)curNote == tieNote && curDelay == 0 && midPos == tieEndPos)
						{
							tieLen += noteLen;
							midPos = tieOffPos;
							midPos += RAREWriteDeltaTime(midData, midPos, tieLen);
							Write8B(&midData[midPos], curNote);
							Write8B(&midData[midPos + 1], 0);
							midPos += 2;
							tieEndPos = midPos;
						}
						else
						{
							tempPos = RAREWriteNoteEvent(midData, midPos, curNote, noteLen, curDelay, firstNote, curTrack, curInst);
							firstNote = 0;
							midPos = tempPos;
							/*Remember where this note's note-off is, in case the next note is tied to it*/
							tieNote = curNote;
							tieLen = noteLen;
							tieEndPos = midPos;
							tieOffPos = midPos - 2 - RAREVarLenSize(noteLen);
						}
						tieFirst = 0;
						curDelay = 0;
						ctrlDelay += noteLen;
						masterDelay += noteLen;
						seqPos++;
					}

					else if (EventMap[command[0]] == RARE_EVENT_UNKNOWN0 || EventMap[command[0]] == RARE_EVENT_NOP)
					{
						seqPos++;
					}

					else if (EventMap[command[0]] == RARE_EVENT_STOP)
					{
						seqEnd = 1;
					}

					else if (EventMap[command[0]] == RARE_EVENT_JUMP || EventMap[command[0]] == RARE_EVENT_JUMP_BACK)
					{
						if (EventMap[command[0]] == RARE_EVENT_JUMP)
						{
							tempPos = RAREReadJumpAddr(&songData[seqPos + 1]);
						}
						else
						{
							/*Relative jump: target = (address of the offset byte) + offset - 256*/
							tempPos = (long)seqPos + 1 + command[1] - 256;
						}

						/*Decide whether to follow the jump or end the channel here*/
						jumpOK = 1;

						/*In pass 0, a jump to a position of the main stream that was already played is the loop
						  (this also catches a jump out of a subroutine, since only main-stream positions are marked)*/
						if (pass == 0 && tempPos >= 0 && tempPos < 0x10000 && visitTime[tempPos] != -1)
						{
							/*A loop with no notes or rests in it would never end: treat it as the end*/
							if (masterDelay > visitTime[tempPos])
							{
								trackLoops[curTrack] = 1;
							}
							trackLoopJump[curTrack] = seqPos;
							jumpOK = 0;
						}

						/*In passes 1 and 2, a channel whose loop is empty ends at that loop instead*/
						else if (pass >= 1 && trackLoops[curTrack] == 0 && seqPos == trackLoopJump[curTrack])
						{
							jumpOK = 0;
						}

						/*A jump outside the song data can't be followed*/
						else if (tempPos < 0 || tempPos >= 0x10000)
						{
							jumpOK = 0;
						}

						if (jumpOK == 1)
						{
							/*The loop jump goes back into the main stream, so leave any subroutine it was made from*/
							if (pass >= 1 && seqPos == trackLoopJump[curTrack])
							{
								inMacro = 0;
								inJsub = 0;
							}
							seqPos = tempPos;
						}
						else
						{
							seqEnd = 1;
						}
					}

					else if (EventMap[command[0]] == RARE_EVENT_WAVEFORM)
					{
						seqPos += 2;
					}

					else if (EventMap[command[0]] == RARE_EVENT_ENV)
					{
						/*The envelope's starting volume (NRx2 high nibble) is the note volume*/
						volSet = command[2] >> 4;
						seqPos += 4;
					}

					else if (EventMap[command[0]] == RARE_EVENT_CALL)
					{
						if (inMacro < 8)
						{
							inMacro++;
							macros[inMacro][0] = ReadLE16(&songData[seqPos + 2]);
							macros[inMacro][1] = command[1];
							macros[inMacro][2] = seqPos + 4;
							seqPos = macros[inMacro][0];
						}
						else
						{
							seqEnd = 1;
						}
					}

					else if (EventMap[command[0]] == RARE_EVENT_RETURN)
					{
						if (inMacro == 0)
						{
							seqEnd = 1;
						}
						else if (macros[inMacro][1] > 1)
						{
							seqPos = macros[inMacro][0];
							macros[inMacro][1]--;
						}
						else
						{
							seqPos = macros[inMacro][2];
							if (inMacro > 0)
							{
								inMacro--;
							}
						}
					}

					else if (EventMap[command[0]] == RARE_EVENT_PAN_L)
					{
						seqPos++;
					}

					else if (EventMap[command[0]] == RARE_EVENT_PAN_R)
					{
						seqPos++;
					}

					else if (EventMap[command[0]] == RARE_EVENT_PAN_LR)
					{
						seqPos++;
					}

					else if (EventMap[command[0]] == RARE_EVENT_SWEEP)
					{
						seqPos += 2;
					}

					else if (EventMap[command[0]] == RARE_EVENT_AUTO_LEN_ON)
					{
						autoLen = 1;
						curNoteLen = command[1] * 8;
						seqPos += 2;
					}

					else if (EventMap[command[0]] == RARE_EVENT_AUTO_LEN_OFF)
					{
						autoLen = 0;
						seqPos++;
					}

					else if (EventMap[command[0]] == RARE_EVENT_VIBRATO_ON)
					{
						seqPos += 4;
					}

					else if (EventMap[command[0]] == RARE_EVENT_VIBRATO_OFF)
					{
						seqPos++;
					}

					else if (EventMap[command[0]] == RARE_EVENT_SLIDE_UP)
					{
						pitchBend = 1;
						seqPos += 6;
					}

					else if (EventMap[command[0]] == RARE_EVENT_SLIDE_DOWN)
					{
						pitchBend = 1;
						seqPos += 6;
					}

					else if (EventMap[command[0]] == RARE_EVENT_VOL)
					{
						/*A volume also switches volume alternation off*/
						altOn = 0;
						volSet = command[1] & 0x0F;
						seqPos += 2;
					}

					else if (EventMap[command[0]] == RARE_EVENT_TEMPO)
					{
						songTempo = command[1] * 0.9;
						tempo = songTempo;
						ctrlMidPos++;
						valSize = RAREWriteDeltaTime(ctrlMidData, ctrlMidPos, ctrlDelay);
						ctrlDelay = 0;
						ctrlMidPos += valSize;
						WriteBE24(&ctrlMidData[ctrlMidPos], 0xFF5103);
						ctrlMidPos += 3;
						WriteBE24(&ctrlMidData[ctrlMidPos], 60000000 / tempo);
						ctrlMidPos += 2;
						seqPos += 2;
					}

					else if (EventMap[command[0]] == RARE_EVENT_TEMPO_ADD)
					{
						songTempo = (signed char)command[1] * 0.9;
						tempo += songTempo;
						ctrlMidPos++;
						valSize = RAREWriteDeltaTime(ctrlMidData, ctrlMidPos, ctrlDelay);
						ctrlDelay = 0;
						ctrlMidPos += valSize;
						WriteBE24(&ctrlMidData[ctrlMidPos], 0xFF5103);
						ctrlMidPos += 3;
						WriteBE24(&ctrlMidData[ctrlMidPos], 60000000 / tempo);
						ctrlMidPos += 2;
						seqPos += 2;
					}

					else if (EventMap[command[0]] == RARE_EVENT_TRANSPOSE)
					{
						transpose = (signed char)command[1];
						seqPos += 2;
					}

					else if (EventMap[command[0]] == RARE_EVENT_TRANSPOSE_ADD)
					{
						transpose += (signed char)command[1];
						seqPos += 2;
					}

					else if (EventMap[command[0]] == RARE_EVENT_GLOBAL_TRANSPOSE)
					{
						/*Sets the transposition of all four channels: this channel now, the others from this time on*/
						transpose = (signed char)command[1];
						if (pass == 1 && gtCount < MAX_GLOBAL_TRANSPOSE)
						{
							gtTime[gtCount] = masterDelay;
							gtChan[gtCount] = curTrack;
							gtVal[gtCount] = (signed char)command[1];
							gtCount++;
						}
						seqPos += 2;
					}

					else if (EventMap[command[0]] == RARE_EVENT_VIBRATO_DELAY)
					{
						seqPos += 5;
					}

					else if (EventMap[command[0]] == RARE_EVENT_DUTY_LEN1)
					{
						volSet = 2;
						seqPos++;
					}

					else if (EventMap[command[0]] == RARE_EVENT_DUTY_LEN2)
					{
						volSet = 8;
						seqPos++;
					}

					else if (EventMap[command[0]] == RARE_EVENT_DUTY_LEN3)
					{
						volSet = 9;
						seqPos++;
					}

					else if (EventMap[command[0]] == RARE_EVENT_DUTY_LEN4)
					{
						volSet = 7;
						seqPos++;
					}

					else if (EventMap[command[0]] == RARE_EVENT_NOTE_LEN1)
					{
						autoLen = 1;
						curNoteLen = 1 * 8;
						seqPos++;
					}

					else if (EventMap[command[0]] == RARE_EVENT_NOTE_LEN2)
					{
						autoLen = 1;
						curNoteLen = 2 * 8;
						seqPos++;
					}

					else if (EventMap[command[0]] == RARE_EVENT_NOTE_LEN3)
					{
						autoLen = 1;
						curNoteLen = 3 * 8;
						seqPos++;
					}

					else if (EventMap[command[0]] == RARE_EVENT_NOTE_LEN4)
					{
						autoLen = 1;
						curNoteLen = 4 * 8;
						seqPos++;
					}

					else if (EventMap[command[0]] == RARE_EVENT_NOTE_LEN8)
					{
						autoLen = 1;
						curNoteLen = 8 * 8;
						seqPos++;
					}

					else if (EventMap[command[0]] == RARE_EVENT_NOTE_LEN12)
					{
						autoLen = 1;
						curNoteLen = 12 * 8;
						seqPos++;
					}

					else if (EventMap[command[0]] == RARE_EVENT_VOL1)
					{
						/*A volume also switches volume alternation off*/
						altOn = 0;
						volSet = 1;
						seqPos++;
					}

					else if (EventMap[command[0]] == RARE_EVENT_VOL2)
					{
						/*A volume also switches volume alternation off*/
						altOn = 0;
						volSet = 2;
						seqPos++;
					}

					else if (EventMap[command[0]] == RARE_EVENT_VOL3)
					{
						/*A volume also switches volume alternation off*/
						altOn = 0;
						volSet = 3;
						seqPos++;
					}

					else if (EventMap[command[0]] == RARE_EVENT_VOL4)
					{
						/*A volume also switches volume alternation off*/
						altOn = 0;
						volSet = 4;
						seqPos++;
					}

					else if (EventMap[command[0]] == RARE_EVENT_VOL5)
					{
						/*A volume also switches volume alternation off*/
						altOn = 0;
						volSet = 5;
						seqPos++;
					}

					else if (EventMap[command[0]] == RARE_EVENT_VOL6)
					{
						/*A volume also switches volume alternation off*/
						altOn = 0;
						volSet = 6;
						seqPos++;
					}

					else if (EventMap[command[0]] == RARE_EVENT_VOL7)
					{
						/*A volume also switches volume alternation off*/
						altOn = 0;
						volSet = 7;
						seqPos++;
					}

					else if (EventMap[command[0]] == RARE_EVENT_VOL8)
					{
						/*A volume also switches volume alternation off*/
						altOn = 0;
						volSet = 8;
						seqPos++;
					}

					else if (EventMap[command[0]] == RARE_EVENT_VOL9)
					{
						/*A volume also switches volume alternation off*/
						altOn = 0;
						volSet = 9;
						seqPos++;
					}

					else if (EventMap[command[0]] == RARE_EVENT_VOL10)
					{
						/*A volume also switches volume alternation off*/
						altOn = 0;
						volSet = 10;
						seqPos++;
					}

					else if (EventMap[command[0]] == RARE_EVENT_VOL11)
					{
						/*A volume also switches volume alternation off*/
						altOn = 0;
						volSet = 11;
						seqPos++;
					}

					else if (EventMap[command[0]] == RARE_EVENT_VOL12)
					{
						/*A volume also switches volume alternation off*/
						altOn = 0;
						volSet = 12;
						seqPos++;
					}

					else if (EventMap[command[0]] == RARE_EVENT_VOL14)
					{
						/*A volume also switches volume alternation off*/
						altOn = 0;
						volSet = 14;
						seqPos++;
					}

					else if (EventMap[command[0]] == RARE_EVENT_CALL1)
					{
						if (inMacro < 8)
						{
							inMacro++;
							macros[inMacro][0] = ReadLE16(&songData[seqPos + 1]);
							macros[inMacro][1] = 1;
							macros[inMacro][2] = seqPos + 3;
							seqPos = macros[inMacro][0];
						}
						else
						{
							seqEnd = 1;
						}
					}

					else if (EventMap[command[0]] == RARE_EVENT_CALL2)
					{
						if (inMacro < 8)
						{
							inMacro++;
							macros[inMacro][0] = ReadLE16(&songData[seqPos + 1]);
							macros[inMacro][1] = 2;
							macros[inMacro][2] = seqPos + 3;
							seqPos = macros[inMacro][0];
						}
						else
						{
							seqEnd = 1;
						}
					}

					else if (EventMap[command[0]] == RARE_EVENT_CALL3)
					{
						if (inMacro < 8)
						{
							inMacro++;
							macros[inMacro][0] = ReadLE16(&songData[seqPos + 1]);
							macros[inMacro][1] = 3;
							macros[inMacro][2] = seqPos + 3;
							seqPos = macros[inMacro][0];
						}
						else
						{
							seqEnd = 1;
						}
					}

					else if (EventMap[command[0]] == RARE_EVENT_CALL4)
					{
						if (inMacro < 8)
						{
							inMacro++;
							macros[inMacro][0] = ReadLE16(&songData[seqPos + 1]);
							macros[inMacro][1] = 4;
							macros[inMacro][2] = seqPos + 3;
							seqPos = macros[inMacro][0];
						}
						else
						{
							seqEnd = 1;
						}
					}

					else if (EventMap[command[0]] == RARE_EVENT_CALL5)
					{
						if (inMacro < 8)
						{
							inMacro++;
							macros[inMacro][0] = ReadLE16(&songData[seqPos + 1]);
							macros[inMacro][1] = 5;
							macros[inMacro][2] = seqPos + 3;
							seqPos = macros[inMacro][0];
						}
						else
						{
							seqEnd = 1;
						}
					}

					else if (EventMap[command[0]] == RARE_EVENT_CALL6)
					{
						if (inMacro < 8)
						{
							inMacro++;
							macros[inMacro][0] = ReadLE16(&songData[seqPos + 1]);
							macros[inMacro][1] = 6;
							macros[inMacro][2] = seqPos + 3;
							seqPos = macros[inMacro][0];
						}
						else
						{
							seqEnd = 1;
						}
					}

					else if (EventMap[command[0]] == RARE_EVENT_CALL7)
					{
						if (inMacro < 8)
						{
							inMacro++;
							macros[inMacro][0] = ReadLE16(&songData[seqPos + 1]);
							macros[inMacro][1] = 7;
							macros[inMacro][2] = seqPos + 3;
							seqPos = macros[inMacro][0];
						}
						else
						{
							seqEnd = 1;
						}
					}

					else if (EventMap[command[0]] == RARE_EVENT_CALL8)
					{
						if (inMacro < 8)
						{
							inMacro++;
							macros[inMacro][0] = ReadLE16(&songData[seqPos + 1]);
							macros[inMacro][1] = 8;
							macros[inMacro][2] = seqPos + 3;
							seqPos = macros[inMacro][0];
						}
						else
						{
							seqEnd = 1;
						}
					}

					else if (EventMap[command[0]] == RARE_EVENT_CALL13)
					{
						if (inMacro < 8)
						{
							inMacro++;
							macros[inMacro][0] = ReadLE16(&songData[seqPos + 1]);
							macros[inMacro][1] = 13;
							macros[inMacro][2] = seqPos + 3;
							seqPos = macros[inMacro][0];
						}
						else
						{
							seqEnd = 1;
						}
					}

					else if (EventMap[command[0]] == RARE_EVENT_CALL16)
					{
						if (inMacro < 8)
						{
							inMacro++;
							macros[inMacro][0] = ReadLE16(&songData[seqPos + 1]);
							macros[inMacro][1] = 16;
							macros[inMacro][2] = seqPos + 3;
							seqPos = macros[inMacro][0];
						}
						else
						{
							seqEnd = 1;
						}
					}

					else if (EventMap[command[0]] == RARE_EVENT_VIBRATO_TRILL)
					{
						seqPos++;
					}

					else if (EventMap[command[0]] == RARE_EVENT_TRANSPOSE0)
					{
						transpose = 0;
						seqPos++;
					}

					else if (EventMap[command[0]] == RARE_EVENT_TRANSPOSE7)
					{
						transpose = 7;
						seqPos++;
					}

					else if (EventMap[command[0]] == RARE_EVENT_TRANSPOSE12)
					{
						transpose = 12;
						seqPos++;
					}

					else if (EventMap[command[0]] == RARE_EVENT_DUTY12)
					{
						volSet = command[1] >> 4;
						seqPos += 2;
					}

					else if (EventMap[command[0]] == RARE_EVENT_DUTY25)
					{
						volSet = command[1] >> 4;
						seqPos += 2;
					}

					else if (EventMap[command[0]] == RARE_EVENT_DUTY50)
					{
						volSet = command[1] >> 4;
						seqPos += 2;
					}

					else if (EventMap[command[0]] == RARE_EVENT_DUTY75)
					{
						volSet = command[1] >> 4;
						seqPos += 2;
					}

					else if (EventMap[command[0]] == RARE_EVENT_DUTY75_LEN16)
					{
						/*NRx2 = volume = $40*/
						volSet = 4;
						seqPos++;
					}

					else if (EventMap[command[0]] == RARE_EVENT_DUTY75_LEN32)
					{
						/*NRx2 = volume = $40*/
						volSet = 4;
						seqPos++;
					}

					else if (EventMap[command[0]] == RARE_EVENT_DUTY75_LEN48)
					{
						/*NRx2 = volume = $40*/
						volSet = 4;
						seqPos++;
					}

					else if (EventMap[command[0]] == RARE_EVENT_VIBRATO_PRESET1)
					{
						seqPos += 2;
					}

					else if (EventMap[command[0]] == RARE_EVENT_VIBRATO_PRESET2)
					{
						seqPos += 2;
					}

					else if (EventMap[command[0]] == RARE_EVENT_RETURN_AUTO_LEN_OFF)
					{
						if (inMacro == 0)
						{
							seqEnd = 1;
						}
						else if (macros[inMacro][1] > 1)
						{
							seqPos = macros[inMacro][0];
							macros[inMacro][1]--;
						}
						else
						{
							seqPos = macros[inMacro][2];
							if (inMacro > 0)
							{
								inMacro--;
							}
						}
						autoLen = 0;
					}

					else if (EventMap[command[0]] == RARE_EVENT_RETURN_PAN_LR)
					{
						if (inMacro == 0)
						{
							seqEnd = 1;
						}
						else if (macros[inMacro][1] > 1)
						{
							seqPos = macros[inMacro][0];
							macros[inMacro][1]--;
						}
						else
						{
							seqPos = macros[inMacro][2];
							if (inMacro > 0)
							{
								inMacro--;
							}
						}
					}

					else if (EventMap[command[0]] == RARE_EVENT_NEW_VOL)
					{
						/*A volume also switches volume alternation off*/
						altOn = 0;
						/*Battletoads $37-$45 = volumes 1-15*/
						volSet = command[0] - 0x36;
						seqPos++;
					}

					else if (EventMap[command[0]] == RARE_EVENT_RETURN_RESET)
					{
						altOn = 0;
						autoLen = 0;
						if (inMacro == 0)
						{
							seqEnd = 1;
						}
						else if (macros[inMacro][1] > 1)
						{
							seqPos = macros[inMacro][0];
							macros[inMacro][1]--;
						}
						else
						{
							seqPos = macros[inMacro][2];
							if (inMacro > 0)
							{
								inMacro--;
							}
						}
						autoLen = 0;
					}

					else if (EventMap[command[0]] == RARE_EVENT_VOL_ALT_ON)
					{
						altOn = 1;
						if (drvVers == RARE_VER_MAX)
						{
							/*Monster Max plays x, y, x...: store the nibbles the other way round*/
							altVol = ((command[1] << 4) | (command[1] >> 4)) & 0xFF;
						}
						else
						{
							/*Ragnarok's World and BT&DD play y, x, y...*/
							altVol = command[1];
						}
						seqPos += 2;
					}

					else if (EventMap[command[0]] == RARE_EVENT_VOL_ALT_OFF)
					{
						altOn = 0;
						seqPos++;
					}

					else if (EventMap[command[0]] == RARE_EVENT_VOL_ALT5A)
					{
						altOn = 1;
						altVol = 0x5A;
						seqPos++;
					}

					else if (EventMap[command[0]] == RARE_EVENT_VOL_ALT48)
					{
						altOn = 1;
						altVol = 0x48;
						seqPos++;
					}

					else if (EventMap[command[0]] == RARE_EVENT_ENV2)
					{
						/*snd_env: NRx2, also the volume*/
						volSet = command[1] >> 4;
						seqPos += 2;
					}

					else if (EventMap[command[0]] == RARE_EVENT_DUTY)
					{
						seqPos += 2;
					}

					else if (EventMap[command[0]] == RARE_EVENT_DUTY_ENV40)
					{
						/*NRx1 argument; NRx2 = volume = $40*/
						volSet = 4;
						seqPos += 2;
					}

					else if (EventMap[command[0]] == RARE_EVENT_NOTE_LEN6)
					{
						autoLen = 1;
						curNoteLen = 6 * 8;
						seqPos++;
					}

					else if (EventMap[command[0]] == RARE_EVENT_VIBRATO_PRESET)
					{
						seqPos++;
					}

					else if (EventMap[command[0]] == RARE_EVENT_RESET)
					{
						/*Volume alternation off, fixed length off*/
						altOn = 0;
						autoLen = 0;
						seqPos++;
					}

					else if (EventMap[command[0]] == RARE_EVENT_REPEAT_NOTE)
					{
						/*The next n notes are this note; they are played at the top of the loop*/
						repeatNote = command[1];
						repeatNoteTimes = command[2];
						seqPos += 3;
					}

					else if (EventMap[command[0]] == RARE_EVENT_TRANSPOSE2)
					{
						transpose2 = (signed char)command[1];
						seqPos += 2;
					}

					else if (EventMap[command[0]] == RARE_EVENT_TRANSPOSE_ADD2)
					{
						transpose += 2;
						seqPos++;
					}

					else if (EventMap[command[0]] == RARE_EVENT_TRANSPOSE_SUB2)
					{
						transpose -= 2;
						seqPos++;
					}

					else if (EventMap[command[0]] == RARE_EVENT_TRANSPOSE_ADD5)
					{
						transpose += 5;
						seqPos++;
					}

					else if (EventMap[command[0]] == RARE_EVENT_TRANSPOSE_SUB5)
					{
						transpose -= 5;
						seqPos++;
					}

					else if (EventMap[command[0]] == RARE_EVENT_VOL13)
					{
						/*A volume also switches volume alternation off*/
						altOn = 0;
						volSet = 13;
						seqPos++;
					}

					else if (EventMap[command[0]] == RARE_EVENT_VOL15)
					{
						/*A volume also switches volume alternation off*/
						altOn = 0;
						volSet = 15;
						seqPos++;
					}

					else if (EventMap[command[0]] == RARE_EVENT_ENV_DUTY || EventMap[command[0]] == RARE_EVENT_DUTY_ENV)
					{
						/*NRx1, NRx2 (also the volume)*/
						volSet = command[2] >> 4;
						seqPos += 3;
					}

					else if (EventMap[command[0]] == RARE_EVENT_SHORT_SLIDE)
					{
						/*count, delay, step*/
						seqPos += 4;
					}

					/*Donkey Kong Land's ready-made envelopes: the volume is the high nibble*/
					else if (EventMap[command[0]] == RARE_EVENT_ENV22 || EventMap[command[0]] == RARE_EVENT_ENV23)
					{
						volSet = 2;
						seqPos++;
					}

					else if (EventMap[command[0]] == RARE_EVENT_ENV32 || EventMap[command[0]] == RARE_EVENT_ENV33 || EventMap[command[0]] == RARE_EVENT_ENV37 || EventMap[command[0]] == RARE_EVENT_ENV38)
					{
						volSet = 3;
						seqPos++;
					}

					else if (EventMap[command[0]] == RARE_EVENT_ENV51 || EventMap[command[0]] == RARE_EVENT_ENV53 || EventMap[command[0]] == RARE_EVENT_ENV58)
					{
						volSet = 5;
						seqPos++;
					}

					else if (EventMap[command[0]] == RARE_EVENT_ENV61 || EventMap[command[0]] == RARE_EVENT_ENV67 || EventMap[command[0]] == RARE_EVENT_ENV68)
					{
						volSet = 6;
						seqPos++;
					}

					else if (EventMap[command[0]] == RARE_EVENT_ENV71)
					{
						volSet = 7;
						seqPos++;
					}

					else if (EventMap[command[0]] == RARE_EVENT_ENVA1)
					{
						volSet = 10;
						seqPos++;
					}

					/*Loop A: the body runs n times (snd_loop n ... snd_loop_end)*/
					else if (EventMap[command[0]] == RARE_EVENT_REPEATA_START)
					{
						loopACount = command[1];
						seqPos += 2;
						loopAPtr = seqPos;
					}

					else if (EventMap[command[0]] == RARE_EVENT_REPEATA_START2)
					{
						loopACount = 2;
						seqPos++;
						loopAPtr = seqPos;
					}

					else if (EventMap[command[0]] == RARE_EVENT_REPEATA_START3)
					{
						loopACount = 3;
						seqPos++;
						loopAPtr = seqPos;
					}

					else if (EventMap[command[0]] == RARE_EVENT_REPEATA_START4)
					{
						loopACount = 4;
						seqPos++;
						loopAPtr = seqPos;
					}

					else if (EventMap[command[0]] == RARE_EVENT_REPEATA_END)
					{
						loopACount--;
						if (loopACount > 0)
						{
							seqPos = loopAPtr;
						}
						else
						{
							seqPos++;
						}
					}

					/*Loop B: a second, independent loop (Donkey Kong Land 2)*/
					else if (EventMap[command[0]] == RARE_EVENT_REPEATB_START)
					{
						loopBCount = command[1];
						seqPos += 2;
						loopBPtr = seqPos;
					}

					else if (EventMap[command[0]] == RARE_EVENT_REPEATB_END)
					{
						loopBCount--;
						if (loopBCount > 0)
						{
							seqPos = loopBPtr;
						}
						else
						{
							seqPos++;
						}
					}

					/*snd_ret_transpose_0: a return from snd_call that also sets the transposition to 0*/
					else if (EventMap[command[0]] == RARE_EVENT_RETURN_TRANSPOSE0)
					{
						transpose = 0;
						if (inMacro == 0)
						{
							seqEnd = 1;
						}
						else if (macros[inMacro][1] > 1)
						{
							seqPos = macros[inMacro][0];
							macros[inMacro][1]--;
						}
						else
						{
							seqPos = macros[inMacro][2];
							inMacro--;
						}
					}

					/*Jump-and-return slot A (snd_jsub): one level, no count*/
					else if (EventMap[command[0]] == RARE_EVENT_CALL_ALTA)
					{
						jsubRet = seqPos + 3;
						inJsub++;
						seqPos = ReadLE16(&songData[seqPos + 1]);
					}

					else if (EventMap[command[0]] == RARE_EVENT_RETURN_ALTA || EventMap[command[0]] == RARE_EVENT_RETURN_ALTA_AUTO_LEN_OFF || EventMap[command[0]] == RARE_EVENT_RETURN_ALTA_RESET || EventMap[command[0]] == RARE_EVENT_RETURN_ALTA_PAN_LR || EventMap[command[0]] == RARE_EVENT_RETURN_ALTA_TRANSPOSE0)
					{
						if (EventMap[command[0]] == RARE_EVENT_RETURN_ALTA_AUTO_LEN_OFF)
						{
							autoLen = 0;
						}
						else if (EventMap[command[0]] == RARE_EVENT_RETURN_ALTA_RESET)
						{
							autoLen = 0;
							altOn = 0;
						}
						else if (EventMap[command[0]] == RARE_EVENT_RETURN_ALTA_TRANSPOSE0)
						{
							transpose = 0;
						}

						if (jsubRet == 0)
						{
							seqEnd = 1;
						}
						else
						{
							seqPos = jsubRet;
							jsubRet = 0;
							if (inJsub > 0)
							{
								inJsub--;
							}
						}
					}

					/*Jump-and-return slot B (Donkey Kong Land's snd_jsub2)*/
					else if (EventMap[command[0]] == RARE_EVENT_CALL_ALTB)
					{
						jsub2Ret = seqPos + 3;
						inJsub++;
						seqPos = ReadLE16(&songData[seqPos + 1]);
					}

					else if (EventMap[command[0]] == RARE_EVENT_RETURN_ALTB || EventMap[command[0]] == RARE_EVENT_RETURN_ALTB_AUTO_LEN_OFF || EventMap[command[0]] == RARE_EVENT_RETURN_ALTB_TRANSPOSE0)
					{
						if (EventMap[command[0]] == RARE_EVENT_RETURN_ALTB_AUTO_LEN_OFF)
						{
							autoLen = 0;
						}
						else if (EventMap[command[0]] == RARE_EVENT_RETURN_ALTB_TRANSPOSE0)
						{
							transpose = 0;
						}

						if (jsub2Ret == 0)
						{
							seqEnd = 1;
						}
						else
						{
							seqPos = jsub2Ret;
							jsub2Ret = 0;
							if (inJsub > 0)
							{
								inJsub--;
							}
						}
					}

					/*Croc: snd_legato - only the first note is triggered, and the fixed length is 1 tick*/
					else if (EventMap[command[0]] == RARE_EVENT_TIE_ON)
					{
						tieOn = 1;
						tieFirst = 1;
						autoLen = 1;
						curNoteLen = 1 * 8;
						seqPos++;
					}

					/*Croc: snd_legato_off - notes are triggered again, and length bytes are back*/
					else if (EventMap[command[0]] == RARE_EVENT_TIE_OFF)
					{
						tieOn = 0;
						autoLen = 0;
						seqPos++;
					}

					else if (EventMap[command[0]] == RARE_EVENT_VOL0)
					{
						altOn = 0;
						volSet = 0;
						seqPos++;
					}

					else if (EventMap[command[0]] == RARE_EVENT_NOTE_LEN5)
					{
						autoLen = 1;
						curNoteLen = 5 * 8;
						seqPos++;
					}

					else if (EventMap[command[0]] == RARE_EVENT_NOTE_LEN7)
					{
						autoLen = 1;
						curNoteLen = 7 * 8;
						seqPos++;
					}

					/*Unknown command*/
					else
					{
						seqPos++;
					}

					/*A repeated note took no note byte from the data (only its length byte, if any)*/
					if (repPlaying == 1)
					{
						seqPos--;
					}
				}

				if (pass == 0)
				{
					/*A looping channel's length is the time it first reaches its loop jump*/
					trackEndTime[curTrack] = masterDelay;
				}

				/*End of track, after any rests at the end*/
				midPos += RAREWriteDeltaTime(midData, midPos, curDelay);
				WriteBE24(&midData[midPos], 0xFF2F00);
				midPos += 3;

				/*Calculate MIDI channel size*/
				trackSize = midPos - midTrackBase;
				WriteBE32(&midData[midTrackBase - 4], trackSize);

			}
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

/*Copy the module data from ROM*/
/*Number of bytes a MIDI variable-length value takes*/
int RAREVarLenSize(unsigned int value)
{
	int size = 1;

	while (value > 0x7F)
	{
		value >>= 7;
		size++;
	}
	return size;
}

/*Build a channel's view of memory: bank 0 at $0000, the channel's bank at $4000, and the RAM copy of the song if there is one*/
void RARELoadChannelData(int chan, int romBank, int override, long overrideSrc, long overrideDest)
{
	long j;

	exRomData = (unsigned char*)malloc(bankSize * 2);
	fseek(rom, 0, SEEK_SET);
	fread(exRomData, 1, bankSize, rom);
	fseek(rom, ((romBank - 1) * bankSize), SEEK_SET);
	fread(exRomData + bankSize, 1, bankSize, rom);

	songDataCh[chan] = (unsigned char*)malloc(bankSize * 4);
	for (j = 0; j < (bankSize * 4); j++)
	{
		songDataCh[chan][j] = 0xFF;
	}

	songData = songDataCh[chan];
	RAREcopyData(exRomData, songData, 0x0000, 0x0000);
	if (override == 1)
	{
		RAREcopyData(exRomData, songData, overrideSrc, overrideDest);
	}
	free(exRomData);
}

void RAREcopyData(unsigned char* source, unsigned char* dest, long dataStart, long destStart)
{
	int k = dataStart;
	int l = destStart;

	while (k <= 0x7FFF)
	{
		songData[l] = exRomData[k];
		k++;
		l++;
	}

}
