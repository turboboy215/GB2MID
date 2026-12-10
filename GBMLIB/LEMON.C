/*Lemon Player*/
#include <stdio.h>
#include <string.h>
#include <direct.h>
#include "SHARED.H"
#include "LEMON.H"

#define bankSize 16384

FILE* rom, * mod, * cfg, * dat;
long offset;
long headerOffset;
int i, j;
char outfile[1000000];

unsigned char* modData;
unsigned char* romData;
unsigned char* samData;

long modLength;
int songBank;
int numOrders;
int songSpeed;
int patLen;
int numSongs;
int drvVers;
int songNum;
int fileExit;
int exitError;
int bankAmt;
int orders[64];

/*Note frequency table (MOD periods), indexed by the Lemon note number (0-71)*/
/*Note 0 = C-0 (period 1712), note 12 = C-1 (856), note 24 = C-2 (428)*/
int LemonnoteVals[72] = { 1712, 1616, 1525, 1440, 1357, 1281, 1209, 1141, 1077, 1017, 961, 907,
856, 808, 762, 720, 678, 640, 604, 570, 538, 508, 480, 453,
428, 404, 381, 360, 339, 320, 302, 285, 269, 254, 240, 226,
214, 202, 190, 180, 170, 160, 151, 143, 135, 127, 120, 113,
107, 101,  95,  90,  85,  80,  76,  71,  67,  64,  60,  57,
53, 50, 47, 45, 42, 40, 37, 35, 33, 31, 30, 28 };

/*Strings to check in CFG*/
char string1[100];
char string2[100];
char LemoncheckStrings[6][100] = { "numSongs=", "bank=", "orders=", "speed=", "patLen=", "ver=" };

/*MOD sample numbers for each channel's instruments (samples from WIERZA.MOD)*/
/*WIERZA.MOD: 1-8 = ch1 presets, 9-16 = ch2, 17-24 = ch3 waves, 25-31 = ch4 drums*/
/*Version 1 (standard, 8 instruments per channel)*/
int LemonsampleMapStd[4][8] = { { 1, 2, 3, 4, 5, 6, 7, 8 },
{ 9, 10, 11, 12, 13, 14, 15, 16 },
{ 17, 18, 19, 20, 21, 22, 23, 24 },
{ 25, 26, 27, 28, 29, 30, 31, 0 } };

/*Version 2 (4 instruments per channel), matched to the Absolute X presets:*/
/*ch1: 12.5% decay, 50% with sweep, 12.5% decay, 12.5% decay*/
/*ch2: all 50% decay; ch3: one wave; ch4: bass drum, hihat, snare, cymbal*/
int LemonsampleMap4Inst[4][4] = { { 1, 3, 1, 1 },
{ 11, 11, 11, 11 },
{ 17, 17, 17, 17 },
{ 25, 26, 27, 28 } };

/*The GB ignores the note on ch4, so drums are written at the pitch WIERZA.MOD plays them*/
int LemondrumNote = 48;

/*Function prototypes*/
unsigned short ReadLE16(unsigned char* Data);
void Write8B(unsigned char* buffer, unsigned int value);
void WriteBE32(unsigned char* buffer, unsigned long value);
void WriteBE24(unsigned char* buffer, unsigned long value);
void WriteBE16(unsigned char* buffer, unsigned int value);
void WriteLE16(unsigned char* buffer, unsigned int value);
void WriteLE24(unsigned char* buffer, unsigned long value);
void WriteLE32(unsigned char* buffer, unsigned long value);
void Lemonsong2mod();
int LemonPutFreeEffect(int pat, int row, int effect, int param);

void LemonProc(char parameters[4][100])
{
	drvVers = LEMON_VER_STD;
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

		if (memcmp(string1, LemoncheckStrings[0], 1))
		{
			printf("ERROR: Invalid CFG data!\n");
			exit(1);

		}
		fgets(string1, 5, cfg);
		numSongs = strtol(string1, NULL, 16);
		printf("Total # of songs: %i\n", numSongs);

		/*Skip new line*/
		fgets(string1, 2, cfg);
		/*Get the driver version*/
		fgets(string1, 5, cfg);
		if (memcmp(string1, LemoncheckStrings[5], 1))
		{
			printf("ERROR: Invalid CFG data!\n");
			exit(1);
		}
		fgets(string1, 5, cfg);
		drvVers = strtol(string1, NULL, 16);
		printf("Driver version: %i\n", drvVers);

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
				if (memcmp(string1, LemoncheckStrings[1], 1))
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

				/*Get the number of orders*/
				fgets(string1, 8, cfg);
				if (memcmp(string1, LemoncheckStrings[2], 1))
				{
					exitError = 1;
				}
				fgets(string1, 5, cfg);
				{
					numOrders = strtol(string1, NULL, 16);
				}

				printf("Song %i total # orders: %01X\n", songNum, numOrders);

				/*Skip new line*/
				fgets(string1, 2, cfg);

				printf("Song %i orders: ", songNum);

				/*Get all order pointers into array*/
				for (i = 0; i < numOrders; i++)
				{
					fgets(string1, 9, cfg);
					fgets(string1, 5, cfg);
					orders[i] = strtol(string1, NULL, 16);
					fgets(string1, 3, cfg);
					printf("0x%04X", orders[i]);
					if (i != (numOrders - 1))
					{
						printf(", ");
					}
					else
					{
						printf("\n");
					}
				}

				/*Get the song speed*/
				fgets(string1, 7, cfg);
				if (memcmp(string1, LemoncheckStrings[3], 1))
				{
					exitError = 1;
				}
				fgets(string1, 5, cfg);
				{
					songSpeed = strtol(string1, NULL, 16);
				}

				printf("Song %i speed: %01X\n", songNum, songSpeed);

				/*Skip new line*/
				fgets(string1, 2, cfg);

				/*Get the pattern length*/
				fgets(string1, 8, cfg);
				if (memcmp(string1, LemoncheckStrings[4], 1))
				{
					exitError = 1;
				}
				fgets(string1, 5, cfg);
				{
					patLen = strtol(string1, NULL, 16);
				}

				printf("Song %i pattern length: %01X\n", songNum, patLen);

				Lemonsong2mod();
				free(romData);

				songNum++;
			}
		}

		fclose(cfg);
	}

}

/*Convert the song data to MOD*/
void Lemonsong2mod()
{
	int curPat = 0;
	long curPtr;
	long nextPtr;
	unsigned char command[4];
	long patPos = 0;
	long modPos = 0;
	long tempPos = 0;
	int channels = 4;
	int curNote = 0;
	int totalPos = 0;
	int highestPos = 0;
	int curRow = 0;
	int curChan = 0;
	int curInst = 0;
	int curEffect = 0;
	int curEffectVal = 0;
	int i = 0;
	int tempVal;
	int maskArray[16];
	int curPattern[16];
	int curCel;

	modLength = 0x100000;
	modData = ((unsigned char*)malloc(modLength));

	for (i = 0; i < modLength; i++)
	{
		modData[i] = 0;
	}
	sprintf(outfile, "song%i.mod", songNum);
	if ((mod = fopen(outfile, "wb")) == NULL)
	{
		printf("ERROR: Unable to write to file song%i.mod!\n", songNum);
		exit(2);
	}

	else
	{

		switch (drvVers)
		{
		case LEMON_VER_STD:
			/*Fall-through*/
		default:
			LEMON_STATUS_NONE = 0x00;
			LEMON_STATUS_VOL = 0x01;
			LEMON_STATUS_PAN = 0x02;
			LEMON_STATUS_NOP = 0x03;
			break;
		}
		if ((dat = fopen("LPDAT1.DAT", "rb")) == NULL)
		{
			printf("ERROR: Unable to open configuration file LPDAT1.DAT!\n");
			exit(1);
		}
		else
		{
			/*Write MOD header*/
			fprintf(mod, "GB2MID conversion   ");

			/*Copy sample header data (31 samples x 30 bytes = 930 bytes, WIERZA.MOD $14-$3B5)*/
			samData = ((unsigned char*)malloc(930));
			fread(samData, 1, 930, dat);
			fwrite(samData, 930, 1, mod);
			free(samData);
			fclose(dat);
		}

		/*Now add the pattern table*/
		modPos = 0;
		/*Number of song positions*/
		Write8B(&modData[modPos], numOrders);
		tempPos = modPos;
		modPos++;
		/*Set this byte to 127*/
		Write8B(&modData[modPos], 127);
		modPos++;
		/*Fill in the pattern table*/
		for (j = 0; j < numOrders; j++)
		{
			Write8B(&modData[modPos], j);
			modPos++;
		}
		/*Skip to end of pattern data area*/
		modPos += 128 - numOrders;
		/*Put in the initials M.K.*/
		sprintf((char*)&modData[modPos], "M.K.");
		modPos += 4;

		/*Now for the actual pattern data...*/
		for (curPat = 0; curPat < numOrders; curPat++)
		{
			patPos = orders[curPat];

			for (curRow = 0; curRow < 64; curRow++)
			{
				for (curChan = 0; curChan < 4; curChan++)
				{
					curCel = ReadLE16(&romData[patPos]);
					/*Note (bits 9-15, 0x48 = no note)*/
					curNote = curCel >> 9;
					/*Instrument*/
					if (drvVers == LEMON_VER_4INST)
					{
						/*Older player: 4 instruments per channel (bits 7-8), bit 6 is ignored*/
						curInst = (curCel & 0x180) >> 7;
					}
					else
					{
						/*Standard player: 8 instruments per channel (bits 6-8)*/
						curInst = (curCel & 0x1C0) >> 6;
					}
					/*Effect*/
					curEffect = (curCel & 0x30) >> 4;

					switch (curEffect)
					{
					case 0x00:
						curEffect = 0x00;
						break;
					case 0x01:
						curEffect = 0x0C;
						break;
					case 0x02:
						curEffect = 0x08;
						break;
					case 0x03:
						curEffect = 0x00;
						break;
					default:
						curEffect = 0x00;
						break;
					}

					/*Effect parameter (bits 0-3)*/
					curEffectVal = curCel & 0x0F;

					/*Convert the parameter back to the MOD's value*/
					if (curEffect == 0x0C)
					{
						/*Volume: 0-15 -> C00-C40*/
						curEffectVal = (curEffectVal * 64 + 14) / 15;
					}
					else if (curEffect == 0x08)
					{
						/*Pan: 0/8/F -> 800/880/8F0*/
						curEffectVal = curEffectVal << 4;
					}
					else
					{
						curEffectVal = 0;
					}

					/*Now write to the MOD file*/
					/*Byte 0: instrument high nibble + period high bits, byte 1: period low*/
					/*Byte 2: instrument low nibble + effect, byte 3: effect parameter*/

					if (curNote < 72)
					{
						/*Sample number from the channel's preset table*/
						if (drvVers == LEMON_VER_4INST)
						{
							curInst = LemonsampleMap4Inst[curChan][curInst];
						}
						else
						{
							/*Channel 4 instrument 8 has no sample in WIERZA.MOD (0)*/
							curInst = LemonsampleMapStd[curChan][curInst];
						}

						/*Drums (ch4) always play at the same pitch on the GB*/
						if (curChan == 3)
						{
							curNote = LemondrumNote;
						}
						tempVal = LemonnoteVals[curNote];
						Write8B(&modData[modPos], (curInst & 0xF0) | ((tempVal >> 8) & 0x0F));
						Write8B(&modData[modPos + 1], tempVal & 0xFF);
						Write8B(&modData[modPos + 2], ((curInst & 0x0F) << 4) | curEffect);
					}
					else
					{
						/*No note (0x48), so no instrument either*/
						Write8B(&modData[modPos], 0);
						Write8B(&modData[modPos + 1], 0);
						Write8B(&modData[modPos + 2], curEffect);
					}
					Write8B(&modData[modPos + 3], curEffectVal);
					modPos += 4;
					patPos += 2;
				}
			}
		}

		/*Tempo: the GB plays one row every songSpeed frames at 59.73 Hz.*/
		/*In the MOD: speed = songSpeed ticks per row, tempo 149 BPM (= 59.73 ticks per second)*/
		if (LemonPutFreeEffect(0, 0, 0x0F, songSpeed) == 0 || LemonPutFreeEffect(0, 0, 0x0F, 149) == 0)
		{
			printf("WARNING: No free effect slot for the speed/tempo in the first row!\n");
		}

		/*Short patterns: end each pattern early with a pattern break*/
		if (patLen < 64)
		{
			for (curPat = 0; curPat < numOrders; curPat++)
			{
				if (LemonPutFreeEffect(curPat, patLen - 1, 0x0D, 0) == 0)
				{
					printf("WARNING: No free effect slot for the pattern break in pattern %i!\n", curPat);
				}
			}
		}

		/*Output converted pattern data (song length byte is at offset 950)*/
		fseek(mod, 950, SEEK_SET);
		fwrite(modData, modPos, 1, mod);
		free(modData);

		/*Now copy sample data*/
		if ((dat = fopen("LPDAT2.DAT", "rb")) == NULL)
		{
			printf("ERROR: Unable to open configuration file LPDAT2.DAT!\n");
			exit(1);
		}
		else
		{
			/*Copy sample header data*/
			samData = ((unsigned char*)malloc(380850));
			fread(samData, 1, 380850, dat);
			fseek(mod, 950 + modPos, SEEK_SET);
			fwrite(samData, 380850, 1, mod);
			free(samData);
			fclose(dat);
		}
		fclose(mod);
	}
}

/*Put an effect into the first cell of a row that has no effect yet*/
/*Returns 1 if done, 0 if all four channels already have an effect*/
int LemonPutFreeEffect(int pat, int row, int effect, int param)
{
	int chan;
	long cellPos;

	for (chan = 0; chan < 4; chan++)
	{
		/*Pattern data starts after the song length, restart byte, 128 orders and "M.K."*/
		cellPos = 134 + (pat * 1024) + (row * 16) + (chan * 4);
		if ((modData[cellPos + 2] & 0x0F) == 0 && modData[cellPos + 3] == 0)
		{
			modData[cellPos + 2] = (modData[cellPos + 2] & 0xF0) | effect;
			modData[cellPos + 3] = param;
			return 1;
		}
	}
	return 0;
}
