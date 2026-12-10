/*Codemasters? (Micro Machines 1/2)*/
#include <stdio.h>
#include <string.h>
#include <direct.h>
#include "SHARED.H"
#include "MICRO.H"

#define bankSize 16384

/*XM note for frequency-table entry 0 (C2). The samples in xmdata.dat are 64-byte
  single cycles, which sound an octave below the XM note, so C2 is written as C-3.*/
#define XM_NOTE_BASE 37
  /*XM note used for the noise drums on channel 4*/
#define XM_NOISE_NOTE 49

FILE* rom, * xm, * data;
long bank;
long offset;
long tableOffset;
int i, j;
char outfile[1000000];
int songNum;
long curPtr;
long songPtr;
long patTab;
long patBaseTab;
long transposeTab;
long insTab;
long freqTab;
long waveTab;
long orderListBase;
long bankAmt;
int curVol;
int drvVers;
int songTempo;
int songTrans[2];
int curInst;
int progBank;

unsigned char* romData;
unsigned char* xmData;
unsigned char* endData;
long xmLength;

/*Function prototypes*/
unsigned short ReadLE16(unsigned char* Data);
unsigned short ReadBE16(unsigned char* Data);
void Write8B(unsigned char* buffer, unsigned int value);
void WriteBE32(unsigned char* buffer, unsigned long value);
void WriteBE24(unsigned char* buffer, unsigned long value);
void WriteBE16(unsigned char* buffer, unsigned int value);
void WriteLE16(unsigned char* buffer, unsigned int value);
void WriteLE24(unsigned char* buffer, unsigned long value);
void WriteLE32(unsigned char* buffer, unsigned long value);
void Microsong2xm(int songNum, long songPtr);
int MicroGetPatternRows(long seqPos, int* jumpArg);
int MicroSlideToXM(int amount, int noteIdx);
int MicroClampXMNote(int note);

void MicroProc(int bank)
{
	drvVers = MICRO_VER_MM1;
	curVol = 120;
	curInst = 0;
	progBank = 0;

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

	/*Micro Machines 1*/
	if (bank == 0x0F)
	{
		drvVers = MICRO_VER_MM1;
		tableOffset = 0x6F8F;
		printf("Song table: 0x%04X\n", tableOffset);
		transposeTab = 0x6CAB;
		printf("Song transpose table: 0x%04X\n", transposeTab);
		patTab = 0x6F00;
		printf("Pattern table: 0x%04X\n", patTab);
		freqTab = 0x6BC7;
		waveTab = 0x6BA7;
		orderListBase = 0x6F56;

		i = tableOffset;
		songNum = 1;

		while (songNum <= 12)
		{
			songPtr = ReadLE16(&romData[i]);
			printf("Song %i: 0x%04X\n", songNum, songPtr);
			Microsong2xm(songNum, songPtr);
			i += 2;
			songNum++;
		}
	}
	/*Micro Machines 2*/
	else
	{
		drvVers = MICRO_VER_MM2;
		tableOffset = 0x58AA;
		transposeTab = 0x567A;
		freqTab = 0x5596;
		waveTab = 0x5576;
		i = tableOffset;
		songNum = 1;
		while (songNum <= 7)
		{
			songPtr = ReadLE16(&romData[i]);
			printf("Song %i order list: 0x%04X\n", songNum, songPtr);
			patTab = ReadLE16(&romData[i + 2]);
			printf("Song %i pattern table: 0x%04X\n", songNum, patTab);
			patBaseTab = ReadLE16(&romData[i + 4]);
			printf("Song %i pattern base table: 0x%04X\n", songNum, patBaseTab);
			insTab = ReadLE16(&romData[i + 6]);
			printf("Song %i instrument table: 0x%04X\n", songNum, insTab);
			Microsong2xm(songNum, songPtr);
			i += 8;
			songNum++;
		}
	}

	free(romData);
}

/*Find the number of rows in a pattern and its JUMP argument (-1 if none)*/
int MicroGetPatternRows(long seqPos, int* jumpArg)
{
	int rows = 0;
	int stop = 0;
	int ch = 0;
	unsigned char cmd;

	*jumpArg = -1;

	while (rows < 64 && stop == 0)
	{
		for (ch = 0; ch < 3; ch++)
		{
			while (romData[seqPos] > MICRO_STATUS_NOTE_MAX)
			{
				cmd = romData[seqPos] & 0x07;
				if (cmd == 3)
				{
					stop = 1;
				}
				else if (cmd == 4)
				{
					stop = 1;
					*jumpArg = romData[seqPos + 1];
				}
				seqPos += 2;
			}
			/*Note byte*/
			seqPos++;
		}
		rows++;
	}
	return rows;
}

/*Convert a driver slide amount (frequency-value units per frame) to an XM 1xx/2xx parameter (1/16 semitone per tick) at the given note*/
int MicroSlideToXM(int amount, int noteIdx)
{
	int diff;
	int param;

	if (noteIdx < 0)
	{
		noteIdx = 0;
	}
	if (noteIdx > 82)
	{
		noteIdx = 82;
	}
	/*Size of one semitone in frequency-value units at this note*/
	diff = ReadLE16(&romData[freqTab + (noteIdx * 2)]) - ReadLE16(&romData[freqTab + ((noteIdx + 1) * 2)]);
	if (diff < 1)
	{
		diff = 1;
	}
	param = ((amount * 16) + (diff / 2)) / diff;
	if (param < 1)
	{
		param = 1;
	}
	if (param > 0xFF)
	{
		param = 0xFF;
	}
	return param;
}

/*Keep XM notes in the range C-0 to B-7*/
int MicroClampXMNote(int note)
{
	if (note < 1)
	{
		note = 1;
	}
	if (note > 96)
	{
		note = 96;
	}
	return note;
}

/*Convert the song data to XM*/
void Microsong2xm(int songNum, long songPtr)
{
	long orderPos[256];
	long orderPat[256];
	int orderBits[256];
	int orderRows[256];
	int numOrders = 0;
	int restartPos = 0;
	int found = 0;
	long ordPos = 0;
	int jumpArg = 0;
	unsigned char ordByte;
	int patNum = 0;
	long seqPos = 0;
	long xmPos = 0;
	long patHdrPos = 0;
	long patDataStart = 0;
	int channels = 4;
	int defTicks = 6;
	int bpm = 150;
	int curOrder = 0;
	int row = 0;
	int ch = 0;
	int k = 0;
	int l = 0;
	unsigned char cmd;
	unsigned char arg;
	unsigned char note;
	unsigned char mask;
	/*Cells: note, instrument, volume column, effect, effect parameter*/
	unsigned char cells[64][4][5];
	int transposes[2];
	int curInsts[2];
	int lastIdx[2];
	int curWave = 0;
	int slideMul = 1;
	int speedVal = 0;
	int slideDir = 0;
	int slideAmt = 0;
	int noteIdx = 0;
	long wavePtr = 0;
	int noiseOn = 0;
	int noiseVol = 0;
	int waveNote = 0;
	int waveLevel = 0;

	xmLength = 0x80000;
	xmData = ((unsigned char*)malloc(xmLength));

	for (l = 0; l < xmLength; l++)
	{
		xmData[l] = 0;
	}

	sprintf(outfile, "song%d.xm", songNum);
	if ((xm = fopen(outfile, "wb")) == NULL)
	{
		printf("ERROR: Unable to write to file song%d.xm!\n", songNum);
		exit(2);
	}
	else
	{

		switch (drvVers)
		{
		case MICRO_VER_MM1:
			/*Fall-through*/
		case MICRO_VER_MM2:
		default:
			MICRO_STATUS_NO_NOTE = 0x00;
			MICRO_STATUS_NOTE_MIN = 0x01;
			MICRO_STATUS_NOTE_MAX = 0x7F;
			EventMap[0x80] = MICRO_EVENT_PROG_CHANGE;
			EventMap[0x81] = MICRO_EVENT_SPEED;
			EventMap[0x82] = MICRO_EVENT_VOL;
			EventMap[0x83] = MICRO_EVENT_BREAK;
			EventMap[0x84] = MICRO_EVENT_JUMP;
			EventMap[0x85] = MICRO_EVENT_SLIDE_UP;
			EventMap[0x86] = MICRO_EVENT_SLIDE_DOWN;
			EventMap[0x87] = MICRO_EVENT_NOP1;
			MICRO_PATTERN_STATUS_STOP = 0xFE;
			MICRO_PATTERN_STATUS_RESTART = 0xFF;
			break;
		}

		/*Follow the order list. Every order position becomes its own XM pattern, so
		  pattern breaks and jumps are handled by the pattern lengths and the order list.*/
		ordPos = songPtr;
		numOrders = 0;
		restartPos = 0;

		while (numOrders < 256)
		{
			/*Position already played: the song loops back to it*/
			found = 0;
			for (k = 0; k < numOrders; k++)
			{
				if (orderPos[k] == ordPos)
				{
					restartPos = k;
					found = 1;
					break;
				}
			}
			if (found == 1)
			{
				break;
			}

			ordByte = romData[ordPos];

			if (drvVers == MICRO_VER_MM2 && ordByte == MICRO_PATTERN_STATUS_STOP)
			{
				/*The song stops here; XM can't stop, so it restarts from the beginning*/
				restartPos = 0;
				break;
			}
			else if (drvVers == MICRO_VER_MM2 && ordByte == MICRO_PATTERN_STATUS_RESTART)
			{
				ordPos = songPtr;
				continue;
			}

			if (drvVers == MICRO_VER_MM1)
			{
				patNum = ordByte & 0x7F;
				orderPat[numOrders] = 0x4000 + ReadLE16(&romData[patTab + (patNum * 2)]);
				orderBits[numOrders] = 0;
			}
			else
			{
				patNum = ordByte & 0x1F;
				orderPat[numOrders] = patBaseTab + ReadLE16(&romData[patTab + (patNum * 2)]);
				orderBits[numOrders] = ordByte >> 5;
			}
			orderPos[numOrders] = ordPos;
			orderRows[numOrders] = MicroGetPatternRows(orderPat[numOrders], &jumpArg);
			numOrders++;

			if (jumpArg >= 0)
			{
				/*MM1: offset from the start of all the order lists; MM2: from the song's own list*/
				if (drvVers == MICRO_VER_MM1)
				{
					ordPos = orderListBase + jumpArg;
				}
				else
				{
					ordPos = songPtr + jumpArg;
				}
			}
			else
			{
				ordPos++;
			}
		}

		printf("Song %i: %i patterns, restart at %i\n", songNum, numOrders, restartPos);

		xmPos = 0;
		/*Write the header*/
		sprintf((char*)&xmData[xmPos], "Extended Module: ");
		xmPos += 17;
		sprintf((char*)&xmData[xmPos], "                     ");
		xmPos += 20;
		Write8B(&xmData[xmPos], 0x1A);
		xmPos++;
		sprintf((char*)&xmData[xmPos], "FastTracker v2.00   ");
		xmPos += 20;
		WriteBE16(&xmData[xmPos], 0x0401);
		xmPos += 2;

		/*Header size: 20 + number of patterns (256)*/
		WriteLE32(&xmData[xmPos], 276);
		xmPos += 4;

		/*Song length*/
		WriteLE16(&xmData[xmPos], numOrders);
		xmPos += 2;

		/*Restart position*/
		WriteLE16(&xmData[xmPos], restartPos);
		xmPos += 2;

		/*Number of channels*/
		WriteLE16(&xmData[xmPos], channels);
		xmPos += 2;

		/*Number of patterns*/
		WriteLE16(&xmData[xmPos], numOrders);
		xmPos += 2;

		/*Number of instruments*/
		WriteLE16(&xmData[xmPos], 32);
		xmPos += 2;

		/*Flags: Linear frequency*/
		WriteLE16(&xmData[xmPos], 1);
		xmPos += 2;

		/*Default tempo (ticks): the driver starts every song at speed 6*/
		WriteLE16(&xmData[xmPos], defTicks);
		xmPos += 2;

		/*Default tempo (BPM): 150 BPM = 60 ticks per second, one tick per Game Boy frame*/
		WriteLE16(&xmData[xmPos], bpm);
		xmPos += 2;

		/*Pattern table*/
		for (l = 0; l < numOrders; l++)
		{
			Write8B(&xmData[xmPos], l);
			xmPos++;
		}
		xmPos += (256 - l);

		/*Channel state, kept from pattern to pattern*/
		transposes[0] = (signed char)romData[transposeTab + ((songNum - 1) * 2)];
		transposes[1] = (signed char)(romData[transposeTab + ((songNum - 1) * 2)] + romData[transposeTab + ((songNum - 1) * 2) + 1]);
		curInsts[0] = 0;
		curInsts[1] = 0;
		lastIdx[0] = 24;
		lastIdx[1] = 24;
		curWave = 0;
		slideMul = 1;

		/*Write the patterns*/
		for (curOrder = 0; curOrder < numOrders; curOrder++)
		{
			for (row = 0; row < 64; row++)
			{
				for (ch = 0; ch < 4; ch++)
				{
					for (k = 0; k < 5; k++)
					{
						cells[row][ch][k] = 0;
					}
				}
			}

			/*MM2: the order byte's top 3 bits multiply ch2 slides*/
			if (orderBits[curOrder] != 0)
			{
				slideMul = orderBits[curOrder];
			}

			seqPos = orderPat[curOrder];

			for (row = 0; row < orderRows[curOrder]; row++)
			{
				speedVal = 0;

				for (ch = 0; ch < 3; ch++)
				{
					slideDir = 0;
					slideAmt = 0;

					/*Commands*/
					while (romData[seqPos] > MICRO_STATUS_NOTE_MAX)
					{
						cmd = romData[seqPos];
						arg = romData[seqPos + 1];

						if (EventMap[cmd] == MICRO_EVENT_SPEED)
						{
							speedVal = arg + 1;
						}
						else if (ch < 2)
						{
							if (EventMap[cmd] == MICRO_EVENT_PROG_CHANGE)
							{
								curInsts[ch] = arg & 0x0F;
							}
							else if (EventMap[cmd] == MICRO_EVENT_VOL)
							{
								/*The data holds MOD-style volumes (0-64); use them as the composer meant*/
								if (arg > 0x40)
								{
									arg = 0x40;
								}
								cells[row][ch][2] = 0x10 + arg;
							}
							else if (EventMap[cmd] == MICRO_EVENT_SLIDE_UP)
							{
								slideDir = 1;
								slideAmt = arg & 0x3F;
							}
							else if (EventMap[cmd] == MICRO_EVENT_SLIDE_DOWN)
							{
								slideDir = 2;
								slideAmt = arg & 0x3F;
							}
							/*PAT_BREAK and JUMP are already in the pattern lengths and the order list*/
						}
						else
						{
							if (EventMap[cmd] == MICRO_EVENT_PROG_CHANGE)
							{
								curWave = arg & 0x0F;
								/*Instrument 0 (none) cuts ch3 at once*/
								if (ReadLE16(&romData[waveTab + (curWave * 2)]) == 0)
								{
									cells[row][2][0] = 97;
								}
							}
						}
						seqPos += 2;
					}

					/*Note*/
					note = romData[seqPos];
					seqPos++;

					if (ch < 2)
					{
						if (note != MICRO_STATUS_NO_NOTE)
						{
							noteIdx = note + transposes[ch];
							lastIdx[ch] = noteIdx;
							cells[row][ch][0] = MicroClampXMNote(noteIdx + XM_NOTE_BASE);
							cells[row][ch][1] = curInsts[ch] + 1;
						}

						if (slideDir != 0 && slideAmt != 0)
						{
							if (ch == 1 && drvVers == MICRO_VER_MM2)
							{
								slideAmt *= slideMul;
							}
							cells[row][ch][3] = slideDir;
							cells[row][ch][4] = MicroSlideToXM(slideAmt, lastIdx[ch]);
						}
					}
					else if (note != MICRO_STATUS_NO_NOTE)
					{
						/*Ch3: any note restarts the ch3 instrument; its first entry gives the pitch and the noise*/
						wavePtr = ReadLE16(&romData[waveTab + (curWave * 2)]);
						if (wavePtr != 0 && romData[wavePtr] != 0xFF)
						{
							noiseOn = 0;
							if (romData[wavePtr] & 0x80)
							{
								noiseOn = 1;
								noiseVol = romData[wavePtr + 1] & 0x0F;
								wavePtr += 2;
							}
							waveNote = romData[wavePtr] & 0x3F;
							waveLevel = romData[wavePtr + 1];

							/*A noise-only drum has wave note 0: leave ch3 empty*/
							if (noiseOn == 0 || waveNote != 0)
							{
								/*The wave channel sounds an octave below the pulse channels*/
								cells[row][2][0] = MicroClampXMNote(waveNote + XM_NOTE_BASE - 12);
								cells[row][2][1] = 17 + curWave;
								if (waveLevel == 2)
								{
									cells[row][2][2] = 0x10 + 0x20;
								}
								else if (waveLevel == 3)
								{
									cells[row][2][2] = 0x10 + 0x10;
								}
								else if (waveLevel > 3)
								{
									cells[row][2][2] = 0x10;
								}
							}

							if (noiseOn == 1)
							{
								cells[row][3][0] = XM_NOISE_NOTE;
								cells[row][3][1] = 17 + curWave;
								cells[row][3][2] = 0x10 + ((noiseVol * 64) / 15);
							}
						}
					}
				}

				/*Speed: in the effect column of the first channel that has none free*/
				if (speedVal != 0)
				{
					for (ch = 0; ch < 4; ch++)
					{
						if (cells[row][ch][3] == 0 && cells[row][ch][4] == 0)
						{
							cells[row][ch][3] = 0x0F;
							cells[row][ch][4] = speedVal;
							break;
						}
					}
				}
			}

			/*Pattern header*/
			patHdrPos = xmPos;
			WriteLE32(&xmData[xmPos], 9);
			xmPos += 4;
			Write8B(&xmData[xmPos], 0);
			xmPos++;
			WriteLE16(&xmData[xmPos], orderRows[curOrder]);
			xmPos += 2;
			xmPos += 2;
			patDataStart = xmPos;

			/*Packed pattern data*/
			for (row = 0; row < orderRows[curOrder]; row++)
			{
				for (ch = 0; ch < channels; ch++)
				{
					mask = 0x80;
					for (k = 0; k < 5; k++)
					{
						if (cells[row][ch][k] != 0)
						{
							mask |= (1 << k);
						}
					}

					if (mask == 0x9F)
					{
						for (k = 0; k < 5; k++)
						{
							Write8B(&xmData[xmPos], cells[row][ch][k]);
							xmPos++;
						}
					}
					else
					{
						Write8B(&xmData[xmPos], mask);
						xmPos++;
						for (k = 0; k < 5; k++)
						{
							if (cells[row][ch][k] != 0)
							{
								Write8B(&xmData[xmPos], cells[row][ch][k]);
								xmPos++;
							}
						}
					}
				}
			}

			/*Packed data size*/
			WriteLE16(&xmData[patHdrPos + 7], xmPos - patDataStart);
		}

		fwrite(xmData, xmPos, 1, xm);

		/*Add data to end of XM file*/
		if ((data = fopen("xmdata.dat", "rb")) == NULL)
		{
			printf("ERROR: Unable to open file xmdata.dat!\n");
			exit(1);
		}
		else
		{
			endData = ((unsigned char*)malloc(11744));
			fread(endData, 1, 11744, data);
			fwrite(endData, 11744, 1, xm);
			xmPos += 11744;
			free(endData);
			fclose(data);
		}

		free(xmData);
		fclose(xm);
	}
}
