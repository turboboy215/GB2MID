/*Epoch #1 (GB - Yuji Akagiri)*/
#include <stdio.h>
#include <string.h>
#include <direct.h>
#include <stdlib.h>
#include <stddef.h>
#include "SHARED.H"
#include "EPOCH1.H"

#define bankSize 16384

FILE* rom, * mid;
long bank;
long tablePtrLoc;
long tableOffset;

int i, j;
char outfile[1000000];
int songNum;
int songPtr;
long seqPtrs[4];
long songTempo;
long restartPtr;
long bankAmt;
int curVol;
int curInst;
int drvVers;
int foundTable;
int trackFmt;
int songBase;
int progBank;
long trkCheck;

const char Epoch1MagicBytes[5] = { 0xCB, 0x27, 0x83, 0x5F, 0x7A };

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
unsigned int Epoch1WriteNoteEventOn(unsigned char* buffer, unsigned int pos, unsigned int note, int length, int delay, int firstNote, int curChan, int inst);
unsigned int Epoch1WriteNoteEventOff(unsigned char* buffer, unsigned int pos, unsigned int note, int length, int delay, int firstNote, int curChan, int inst);
int Epoch1WriteDeltaTime(unsigned char* buffer, unsigned int pos, unsigned int value);
int Epoch1EventLength(long pos);
void Epoch1song2mid(int songNum, long songPtr);

int Epoch1WriteDeltaTime(unsigned char* buffer, unsigned int pos, unsigned int value)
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

unsigned int Epoch1WriteNoteEventOn(unsigned char* buffer, unsigned int pos, unsigned int note, int length, int delay, int firstNote, int curChan, int inst)
{
	int deltaValue;
	int midiBank;
	int midiProg;
	int bankChanged;
	unsigned char bankStatus;
	midiBank = inst / 128;
	midiProg = inst % 128;
	bankChanged = (midiBank != progBank);
	deltaValue = Epoch1WriteDeltaTime(buffer, pos, delay);
	pos += deltaValue;

	if (firstNote == 1 || bankChanged == 1)
	{
		if (bankChanged == 1)
		{
			if (curChan != 3)
			{
				bankStatus = 0xB0 | curChan;
			}
			else
			{
				bankStatus = 0xB9;
			}

			/*Bank Select MSB (CC0)*/
			Write8B(&buffer[pos], bankStatus);
			Write8B(&buffer[pos + 1], 0x00);
			Write8B(&buffer[pos + 2], midiBank);
			pos += 3;
			/*Delta 0*/
			Write8B(&buffer[pos], 0);
			pos++;

			/*Bank Select LSB (CC32)*/
			Write8B(&buffer[pos], bankStatus);
			Write8B(&buffer[pos + 1], 0x20);
			Write8B(&buffer[pos + 2], 0x00);
			pos += 3;
			/*Delta 0*/
			Write8B(&buffer[pos], 0);
			pos++;

			progBank = midiBank;
		}
		if (curChan != 3)
		{
			Write8B(&buffer[pos], 0xC0 | curChan);
		}
		else
		{
			Write8B(&buffer[pos], 0xC9);
		}


		Write8B(&buffer[pos + 1], midiProg);
		Write8B(&buffer[pos + 2], 0);

		if (curChan != 3)
		{
			Write8B(&buffer[pos + 3], 0x90 | curChan);
		}
		else
		{
			Write8B(&buffer[pos + 3], 0x99);
		}


		pos += 4;
	}

	Write8B(&buffer[pos], note);
	pos++;
	Write8B(&buffer[pos], curVol);
	pos++;

	return pos;

}

unsigned int Epoch1WriteNoteEventOff(unsigned char* buffer, unsigned int pos, unsigned int note, int length, int delay, int firstNote, int curChan, int inst)
{
	int deltaValue;

	deltaValue = Epoch1WriteDeltaTime(buffer, pos, delay);
	pos += deltaValue;

	if (firstNote == 1)
	{
		if (curChan != 3)
		{
			Write8B(&buffer[pos], 0x90 | curChan);
		}
		else
		{
			Write8B(&buffer[pos], 0x99);
		}
		pos++;
	}

	Write8B(&buffer[pos], note);
	pos++;
	Write8B(&buffer[pos], 0);
	pos++;

	return pos;

}

/*Get the size of a row or command in bytes, as the driver's $E2 scanner counts it*/
int Epoch1EventLength(long pos)
{
	unsigned char cmd = romData[pos];
	int len = 1;

	if (cmd < 0xE0)
	{
		/*Raw length*/
		if ((cmd >> 4) == 0x0D)
		{
			len += 2;
		}
		/*Absolute note*/
		if ((cmd & 0x0F) == 0x06)
		{
			len++;
		}
	}
	else if (cmd != 0xE1)
	{
		/*All other commands (including $FE/$FF) are skipped as 2 bytes*/
		len = 2;
	}

	return len;
}

void Epoch1Proc(int bank, char parameters[4][100])
{
	drvVers = EPOCH1_VER_DOR;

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


	if (parameters[0][0] != 0)
	{
		drvVers = strtol(parameters[0], NULL, 16);
	}

	/*Try to search the bank for song pattern table loader*/
	for (i = bankSize; i < (bankSize * 2); i++)
	{
		if (!memcmp(&romData[i], Epoch1MagicBytes, 5) && foundTable != 1)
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

		while ((ReadLE16(&romData[i])) >= bankSize && (ReadLE16(&romData[i])) < (bankSize * 2))
		{
			songPtr = ReadLE16(&romData[i]);

			/*Stop at the end of the table: tempo must be non-zero and all used tracks must be in the bank*/
			if (romData[songPtr] == 0)
			{
				break;
			}
			for (j = 0; j < 4; j++)
			{
				trkCheck = ReadLE16(&romData[songPtr + 3 + (j * 2)]);
				if (trkCheck != 0 && (trkCheck < bankSize || trkCheck >= (bankSize * 2)))
				{
					break;
				}
			}
			if (j < 4)
			{
				break;
			}

			printf("Song %i: 0x%04X\n", songNum, songPtr);
			Epoch1song2mid(songNum, songPtr);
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
		exit(-1);
	}

}

/*Convert the song data to MIDI*/
void Epoch1song2mid(int songNum, long songPtr)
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
	int ticks = 240;
	int curPass = 0;
	int found = 0;
	int scanCnt = 0;
	int k = 0;
	int repeats[5][3];
	int repeatNum;
	int jumpTimes;
	long lenTab;
	int status;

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

	signed int transpose = 0;

	int firstNote = 1;

	int timeVal = 0;

	int holdNote = 0;
	int octave = 0;
	int noteLenAdd = 0;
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

		/*Tempo: each frame the row counter loses "tempo", and a row adds length * 8,
		so a row lasts (length * 8 / tempo) frames. A length of 48 (= 240 ticks,
		since lengths are multiplied by 5) is treated as a quarter note, so one
		quarter = 384 / tempo frames, at 59.7275 frames per second.*/
		songTempo = romData[songPtr];
		if (songTempo == 0)
		{
			songTempo = 1;
		}
		tempo = (long)((384.0 / songTempo) * (1000000.0 / 59.7275) + 0.5);

		/*Write initial MIDI information for "control" track*/
		WriteBE32(&ctrlMidData[ctrlMidPos], 0x4D54726B);
		ctrlMidPos += 8;
		ctrlMidTrackBase = ctrlMidPos;

		/*Set channel name (blank)*/
		Epoch1WriteDeltaTime(ctrlMidData, ctrlMidPos, 0);
		ctrlMidPos++;
		WriteBE16(&ctrlMidData[ctrlMidPos], 0xFF03);
		Write8B(&ctrlMidData[ctrlMidPos + 2], 0);
		ctrlMidPos += 2;

		/*Set initial tempo*/
		Epoch1WriteDeltaTime(ctrlMidData, ctrlMidPos, 0);
		ctrlMidPos++;
		WriteBE32(&ctrlMidData[ctrlMidPos], 0xFF5103);
		ctrlMidPos += 4;

		/*Microseconds per quarter note*/
		WriteBE24(&ctrlMidData[ctrlMidPos], tempo);
		ctrlMidPos += 3;

		/*Set time signature*/
		Epoch1WriteDeltaTime(ctrlMidData, ctrlMidPos, 0);
		ctrlMidPos++;
		WriteBE24(&ctrlMidData[ctrlMidPos], 0xFF5804);
		ctrlMidPos += 3;
		WriteBE32(&ctrlMidData[ctrlMidPos], 0x04021808);
		ctrlMidPos += 4;

		/*Set key signature*/
		Epoch1WriteDeltaTime(ctrlMidData, ctrlMidPos, 0);
		ctrlMidPos++;
		WriteBE24(&ctrlMidData[ctrlMidPos], 0xFF5902);
		ctrlMidPos += 4;

		/*Every command not listed below sets NR51 (1 parameter byte)*/
		for (j = 0xE0; j < 0x100; j++)
		{
			EventMap[j] = EPOCH1_EVENT_NR51;
		}

		switch (drvVers)
		{
		case EPOCH1_VER_DS:
			EPOCH1_STATUS_NOTE_MIN = 0x00;
			EPOCH1_STATUS_NOTE_MAX = 0xDF;
			EventMap[0xE0] = EPOCH1_EVENT_REPEAT_START;
			EventMap[0xE1] = EPOCH1_EVENT_REPEAT_END;
			EventMap[0xE2] = EPOCH1_EVENT_REPEAT_ALT_END;
			EventMap[0xF0] = EPOCH1_EVENT_PROG_CHANGE;
			EventMap[0xFE] = EPOCH1_EVENT_RESTART;
			EventMap[0xFF] = EPOCH1_EVENT_STOP;
			break;
		case EPOCH1_VER_DOR:
			/*Fall-through*/
		default:
			EPOCH1_STATUS_NOTE_MIN = 0x00;
			EPOCH1_STATUS_NOTE_MAX = 0xDF;
			EventMap[0xE0] = EPOCH1_EVENT_REPEAT_START;
			EventMap[0xE1] = EPOCH1_EVENT_REPEAT_END;
			EventMap[0xE2] = EPOCH1_EVENT_REPEAT_ALT_END;
			EventMap[0xF0] = EPOCH1_EVENT_PROG_CHANGE;
			EventMap[0xFF] = EPOCH1_EVENT_STOP;
			break;
		}

		EPOCH1_STATUS_NOTE = 0x00;
		EPOCH1_STATUS_REST = 0x01;
		EPOCH1_STATUS_TIE = 0x02;

		/*Song header (same in both versions):
		0 = tempo, 1-2 = length table pointer, 3-10 = ch1-ch4 track pointers (0 = unused)*/
		lenTab = ReadLE16(&romData[songPtr + 1]);
		for (curTrack = 0; curTrack < trackCnt; curTrack++)
		{
			seqPtrs[curTrack] = ReadLE16(&romData[songPtr + ((curTrack + 1) * 2) + 1]);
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
			status = EPOCH1_STATUS_NOTE;
			for (j = 0; j < 5; j++)
			{
				repeats[j][0] = 0;
				repeats[j][1] = 0;
				repeats[j][2] = 0;
			}

			/*Add track header*/
			valSize = Epoch1WriteDeltaTime(midData, midPos, 0);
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

			curInst = 0;

			seqPos = seqPtrs[curTrack];
			seqEnd = 0;

			/*Unused track*/
			if (seqPos == 0)
			{
				seqEnd = 1;
			}
			while (seqEnd == 0 && midPos < 48000 && ctrlDelay < 110000 && seqPos < 0x8000)
			{
				command[0] = romData[seqPos];
				command[1] = romData[seqPos + 1];
				command[2] = romData[seqPos + 2];
				command[3] = romData[seqPos + 3];

				highNibble = (command[0] >> 4);
				lowNibble = (command[0] & 15);

				if (command[0] >= EPOCH1_STATUS_NOTE_MIN && command[0] <= EPOCH1_STATUS_NOTE_MAX)
				{

					/*High nibble = length: $D = raw length in the next 2 bytes (little-endian),
					otherwise a word from the song's length table*/
					if (highNibble == 0x0D)
					{
						curNoteLen = ReadLE16(&romData[seqPos + 1]) * 5;
						seqPos += 3;
					}
					else
					{
						curNoteLen = ReadLE16(&romData[lenTab + (highNibble * 2)]) * 5;
						seqPos++;
					}

					/*Low nibble = pitch step (seqPos now points after the length bytes)*/
					if (lowNibble <= 0x05 || lowNibble == 0x07)
					{
						curNote += lowNibble;
						status = EPOCH1_STATUS_NOTE;
					}
					else if (lowNibble == 0x06)
					{
						curNote = romData[seqPos];
						seqPos++;
						status = EPOCH1_STATUS_NOTE;
					}
					else if (lowNibble == 0x08)
					{
						status = EPOCH1_STATUS_REST;
					}
					else if (lowNibble == 0x09)
					{
						status = EPOCH1_STATUS_TIE;
					}
					else
					{
						curNote -= (16 - lowNibble);
						status = EPOCH1_STATUS_NOTE;
					}
					curNote &= 0xFF;

					if (status == EPOCH1_STATUS_REST)
					{
						if (holdNote == 1)
						{
							tempPos = Epoch1WriteNoteEventOff(midData, midPos, lastNote, curNoteLen, curDelay, firstNote, curTrack, curInst);
							curDelay = 0;
							holdNote = 0;
							midPos = tempPos;
						}
						curDelay += curNoteLen;
						ctrlDelay += curNoteLen;
						masterDelay += curNoteLen;
					}
					else if (status == EPOCH1_STATUS_TIE)
					{
						curDelay += curNoteLen;
						ctrlDelay += curNoteLen;
						masterDelay += curNoteLen;
					}
					else
					{
						if (holdNote == 1)
						{
							tempPos = Epoch1WriteNoteEventOff(midData, midPos, lastNote, curNoteLen, curDelay, firstNote, curTrack, curInst);
							curDelay = 0;
							holdNote = 0;
							midPos = tempPos;
						}

						/*Note $10 = C2 (frequency $002C = 65.4 Hz) on the square channels,
						so MIDI note = note + 20. The wave channel plays the same register
						value an octave lower. Noise keeps the old offset (drum mapping).
						curNote itself is not changed, since the next pitch step uses it.*/
						if (curTrack < 2)
						{
							lastNote = curNote + 20;
						}
						else if (curTrack == 2)
						{
							lastNote = curNote + 8;
						}
						else
						{
							lastNote = curNote + 24;
						}
						if (lastNote > 127)
						{
							lastNote = 127;
						}
						tempPos = Epoch1WriteNoteEventOn(midData, midPos, lastNote, curNoteLen, curDelay, firstNote, curTrack, curInst);
						firstNote = 0;
						holdNote = 1;
						midPos = tempPos;
						curDelay = curNoteLen;
						ctrlDelay += curNoteLen;
						masterDelay += curNoteLen;
					}


				}

				/*Loop start: push (return address, passes, pass = 1); max depth 3*/
				else if (EventMap[command[0]] == EPOCH1_EVENT_REPEAT_START)
				{
					if (repeatNum < 3)
					{
						repeatNum++;
						repeats[repeatNum][0] = seqPos + 2;
						repeats[repeatNum][1] = command[1];
						repeats[repeatNum][2] = 1;
						seqPos += 2;
					}
					else
					{
						seqEnd = 1;
					}

				}

				/*Loop end: pass + 1, jump back while pass <= passes*/
				else if (EventMap[command[0]] == EPOCH1_EVENT_REPEAT_END)
				{
					if (repeatNum == 0)
					{
						seqPos++;
					}
					else
					{
						repeats[repeatNum][2]++;

						if ((repeats[repeatNum][1] == 0 && drvVers == EPOCH1_VER_DOR) || repeats[repeatNum][1] == 0xFF)
						{
							/*Doraemon: 0 passes = endless loop around the main part of the song;
							other games use 255 passes ($E0 $FF) for the same thing.
							The loop has now been played once, so end the track.*/
							seqEnd = 1;
						}
						else if (repeats[repeatNum][2] <= repeats[repeatNum][1])
						{
							seqPos = repeats[repeatNum][0];
						}
						else
						{
							repeatNum--;
							seqPos++;
						}
					}
				}

				/*Alternate ending: scan forward from this byte for the first "$E2 p" where
				p = the current pass, and continue after it. If this is the last pass,
				the loop is popped (the last ending has no $E1).*/
				else if (EventMap[command[0]] == EPOCH1_EVENT_REPEAT_ALT_END)
				{
					if (repeatNum == 0)
					{
						seqPos += 2;
					}
					else
					{
						curPass = repeats[repeatNum][2];
						tempPos = seqPos;
						found = 0;
						scanCnt = 0;

						while (found == 0 && tempPos < 0x7FFF && scanCnt < 0x1000)
						{
							if (romData[tempPos] == 0xE2 && romData[tempPos + 1] == curPass)
							{
								found = 1;
							}
							else
							{
								tempPos += Epoch1EventLength(tempPos);
								scanCnt++;
							}
						}

						if (found == 1)
						{
							seqPos = tempPos + 2;
							if (curPass == repeats[repeatNum][1])
							{
								repeatNum--;
							}
						}
						else
						{
							seqEnd = 1;
						}
					}
				}

				else if (EventMap[command[0]] == EPOCH1_EVENT_PROG_CHANGE)
				{
					curInst = command[1];
					firstNote = 1;
					seqPos += 2;
				}

				else if (EventMap[command[0]] == EPOCH1_EVENT_RESTART && drvVers == EPOCH1_VER_DS)
				{
					seqEnd = 1;
				}

				else if (EventMap[command[0]] == EPOCH1_EVENT_STOP)
				{
					seqEnd = 1;
				}

				/*Set panning (NR51) - ignored*/
				else
				{
					seqPos += 2;
				}
			}

			if (holdNote == 1)
			{
				tempPos = Epoch1WriteNoteEventOff(midData, midPos, lastNote, curNoteLen, curDelay, firstNote, curTrack, curInst);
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
