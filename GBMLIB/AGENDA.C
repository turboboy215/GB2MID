/*Agenda*/
#include <stdio.h>
#include <string.h>
#include <direct.h>
#include <stdlib.h>
#include <stddef.h>
#include "SHARED.H"
#include "AGENDA.H"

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
long songPtrs[4];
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

const char AgendaMagicBytes[2] = { 0x19, 0xC3 };

const unsigned char AgendaNoteLens[14] = { 0x40, 0x30, 0x20, 0x18, 0x10, 0x0C, 0x08, 0x06,
0x04, 0x03, 0x02, 0x01, 0x01, 0x01 };
const unsigned char AgendaNoteLensPok[19] = { 0x80, 0x60, 0x40, 0x30, 0x20, 0x18, 0x10, 0x0C,
0x08, 0x06, 0x04, 0x03, 0x02, 0x01, 0x90, 0x48,
0x24, 0x12, 0x09 };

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
void Agendasong2mid(int songNum, long songPtrs[4]);

void AgendaProc(int bank, char parameters[4][100])
{
	drvVers = AGENDA_VER_STD;
	curVol = 120;
	curInst = 0;
	foundTable = 0;

	if (bank < 0x02)
	{
		bank = 0x02;
	}

	if (parameters[0][0] != 0)
	{
		drvVers = strtol(parameters[0], NULL, 16);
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
		if (!memcmp(&romData[i], AgendaMagicBytes, 2) && romData[i - 3] == 0x11)
		{
			foundTable++;
			if (foundTable == 2)
			{
				tablePtrLoc = i - 2;
				printf("Found pointer to song table at address 0x%04X!\n", tablePtrLoc);
				tableOffset = ReadLE16(&romData[tablePtrLoc]);
				printf("Song table starts at 0x%04X...\n", tableOffset);
				foundTable = 1;
				break;
			}

		}
	}

	if (foundTable == 1)
	{
		i = tableOffset;
		songNum = 1;

		while ((ReadLE16(&romData[i])) > bankSize && (ReadLE16(&romData[i])) < (bankSize * 2))
		{
			songPtrs[0] = ReadLE16(&romData[i]);
			printf("Song %i channel 1: 0x%04X\n", songNum, songPtrs[0]);
			songPtrs[1] = ReadLE16(&romData[i + 2]);
			printf("Song %i channel 2: 0x%04X\n", songNum, songPtrs[1]);
			songPtrs[2] = ReadLE16(&romData[i + 4]);
			printf("Song %i channel 3: 0x%04X\n", songNum, songPtrs[2]);
			songPtrs[3] = ReadLE16(&romData[i + 6]);
			printf("Song %i channel 4: 0x%04X\n", songNum, songPtrs[3]);
			Agendasong2mid(songNum, songPtrs);
			i += 8;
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
void Agendasong2mid(int songNum, long songPtrs[4])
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
	int repeats[5][2];
	int repeatNum;
	int jumpTimes;
	long lenTab;
	int noteVal;
	int noteDur;
	int noteDurVal = 255;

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
		case AGENDA_VER_STD:
			/*Fall-through*/
		case AGENDA_VER_POK:
		default:
			AGENDA_STATUS_NOTE_MIN = 0x00;
			AGENDA_STATUS_NOTE_MAX = 0x7F;
			AGENDA_STATUS_NOTE_LEN_MIN = 0x80;
			AGENDA_STATUS_NOTE_LEN_MAX = 0x9F;
			EventMap[0xA0] = AGENDA_EVENT_STOP;
			EventMap[0xA1] = AGENDA_EVENT_LOOP_ON;
			EventMap[0xA2] = AGENDA_EVENT_LOOP_OFF;
			EventMap[0xA3] = AGENDA_EVENT_REPEAT_START;
			EventMap[0xA4] = AGENDA_EVENT_TIE;
			EventMap[0xA5] = AGENDA_EVENT_DEFAULT_LEN;
			EventMap[0xA6] = AGENDA_EVENT_VOL;
			EventMap[0xA7] = AGENDA_EVENT_PAN;
			EventMap[0xA8] = AGENDA_EVENT_ENV_LIST;
			EventMap[0xA9] = AGENDA_EVENT_REPEAT_END;
			EventMap[0xAA] = AGENDA_EVENT_DUTY;
			EventMap[0xAB] = AGENDA_EVENT_SWEEP_LIST;
			EventMap[0xAC] = AGENDA_EVENT_CALL;
			EventMap[0xAD] = AGENDA_EVENT_SWEEP_LIST;
			EventMap[0xAE] = AGENDA_EVENT_WAVEFORM;
			EventMap[0xAF] = AGENDA_EVENT_TEMPO;
			EventMap[0xB0] = AGENDA_EVENT_TUNING;
			EventMap[0xB1] = AGENDA_EVENT_TRANSPOSE;
			EventMap[0xB2] = AGENDA_EVENT_GATE;
			EventMap[0xB3] = AGENDA_EVENT_JUMP;
			EventMap[0xB4] = AGENDA_EVENT_FLAG;
			EventMap[0xB5] = AGENDA_EVENT_RETURN;
			EventMap[0xB6] = AGENDA_EVENT_NR50;
			EventMap[0xB7] = AGENDA_EVENT_VIBRATO;
			break;
		}

		if (drvVers == AGENDA_VER_STD)
		{
			AGENDA_STATUS_REST = 0x00;
		}
		else
		{
			AGENDA_STATUS_REST = 0x7F;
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
			for (j = 0; j < 5; j++)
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

			seqPos = songPtrs[curTrack];
			seqEnd = 0;
			while (seqEnd == 0 && midPos < 48000 && ctrlDelay < 110000 && seqPos < 0x8000)
			{
				command[0] = romData[seqPos];
				command[1] = romData[seqPos + 1];
				command[2] = romData[seqPos + 2];
				command[3] = romData[seqPos + 3];

				if (command[0] >= AGENDA_STATUS_NOTE_MIN && command[0] <= AGENDA_STATUS_NOTE_MAX)
				{
					if (command[1] >= AGENDA_STATUS_NOTE_LEN_MIN && command[1] <= AGENDA_STATUS_NOTE_LEN_MAX)
					{
						if (drvVers == AGENDA_VER_STD)
						{
							curNoteLen = AgendaNoteLens[command[1] - AGENDA_STATUS_NOTE_LEN_MIN] * 5;
						}
						else
						{
							curNoteLen = AgendaNoteLensPok[command[1] - AGENDA_STATUS_NOTE_LEN_MIN] * 5;
						}

						seqPos++;
					}
					else
					{
						curNoteLen = defaultLen;
					}

					if (command[0] == AGENDA_STATUS_REST)
					{
						if (holdNote == 1)
						{
							if (gate == 1)
							{
								noteDur = (curNoteLen / 8) * noteDurVal;
								remDelay = curDelay - noteDur;
								tempPos = WriteNoteEventAltOff(midData, midPos, curNote, curNoteLen, noteDur, firstNote, curTrack, curInst);
								curDelay = remDelay;
								holdNote = 0;
								midPos = tempPos;
							}
							else
							{
								tempPos = WriteNoteEventAltOff(midData, midPos, curNote, curNoteLen, curDelay, firstNote, curTrack, curInst);
								curDelay = 0;
								holdNote = 0;
								midPos = tempPos;
							}
						}
						curDelay += curNoteLen;
						ctrlDelay += curNoteLen;
						if (tie == 1)
						{
							tie++;
						}
						else if (tie == 2)
						{
							tie = 0;
						}
					}
					else
					{
						noteVal = command[0] - AGENDA_STATUS_NOTE_MIN;
						if (tie == 2 && noteVal == lastNote)
						{
							curDelay += curNoteLen;
							ctrlDelay += curNoteLen;
							tie = 0;
						}
						else
						{
							if (holdNote == 1)
							{
								if (gate == 1)
								{
									if (songNum == 5 && curTrack == 2)
									{
										songNum = 5;
									}
									noteDur = (curNoteLen / 8) * noteDurVal;
									if (noteDur <= curDelay)
									{
										remDelay = curDelay - noteDur;
										tempPos = WriteNoteEventAltOff(midData, midPos, curNote, curNoteLen, noteDur, firstNote, curTrack, curInst);
										curDelay = remDelay;
										holdNote = 0;
										midPos = tempPos;
									}
									else
									{
										tempPos = WriteNoteEventAltOff(midData, midPos, curNote, curNoteLen, curDelay, firstNote, curTrack, curInst);
										curDelay = 0;
										holdNote = 0;
										midPos = tempPos;
									}


								}
								else
								{
									tempPos = WriteNoteEventAltOff(midData, midPos, curNote, curNoteLen, curDelay, firstNote, curTrack, curInst);
									curDelay = 0;
									holdNote = 0;
									midPos = tempPos;
								}

							}
							curNote = noteVal + transpose;
							if (curTrack == 2)
							{
								curNote -= 12;
							}
							else if (curTrack == 3)
							{
								curNote += 24;
							}
							tempPos = WriteNoteEventAltOn(midData, midPos, curNote, curNoteLen, curDelay, firstNote, curTrack, curInst);
							firstNote = 0;
							holdNote = 1;
							midPos = tempPos;
							curDelay = curNoteLen;
							ctrlDelay += curNoteLen;
							lastNote = noteVal;
							if (tie == 1)
							{
								tie++;
							}
						}
					}
					seqPos++;
				}

				else if (command[0] >= AGENDA_STATUS_NOTE_LEN_MIN && command[0] <= AGENDA_STATUS_NOTE_LEN_MAX)
				{
					seqPos++;
				}

				else if (EventMap[command[0]] == AGENDA_EVENT_STOP)
				{
					seqEnd = 1;
				}

				else if (EventMap[command[0]] == AGENDA_EVENT_LOOP_ON)
				{
					seqPos++;
				}

				else if (EventMap[command[0]] == AGENDA_EVENT_LOOP_OFF)
				{
					seqPos++;
				}

				else if (EventMap[command[0]] == AGENDA_EVENT_REPEAT_START)
				{
					if (curTrack == 2)
					{
						curTrack = 2;
					}
					repeats[0][0] = seqPos + 1;
					seqPos++;
				}

				else if (EventMap[command[0]] == AGENDA_EVENT_TIE)
				{
					tie = 1;
					seqPos++;
				}

				else if (EventMap[command[0]] == AGENDA_EVENT_DEFAULT_LEN)
				{
					if (drvVers == AGENDA_VER_STD)
					{
						defaultLen = AgendaNoteLens[command[1] - AGENDA_STATUS_NOTE_LEN_MIN] * 5;
					}
					else
					{
						defaultLen = AgendaNoteLensPok[command[1] - AGENDA_STATUS_NOTE_LEN_MIN] * 5;
					}
					seqPos += 2;
				}

				else if (EventMap[command[0]] == AGENDA_EVENT_VOL)
				{
					if (curTrack != 2)
					{
						curVol = command[1] * 8;

						if (curVol < 1)
						{
							curVol = 10;
						}
						if (curVol > 120)
						{
							curVol = 120;
						}
					}
					else
					{
						if (command[1] <= 1)
						{
							curVol = 1;
						}
						else if (command[1] >= 2 && command[1] <= 5)
						{
							curVol = 30;
						}
						else if (command[1] >= 6 && command[1] <= 9)
						{
							curVol = 60;
						}
						else
						{
							curVol = 120;
						}
					}
					seqPos += 2;
				}

				else if (EventMap[command[0]] == AGENDA_EVENT_PAN)
				{
					seqPos += 2;
				}

				else if (EventMap[command[0]] == AGENDA_EVENT_ENV_LIST)
				{
					seqPos += 3;
				}

				else if (EventMap[command[0]] == AGENDA_EVENT_REPEAT_END)
				{
					if (drvVers == AGENDA_VER_POK && command[1] == 0xFF)
					{
						seqEnd = 1;
					}
					else
					{
						if (repeats[0][1] < (command[1]))
						{
							seqPos = repeats[0][0];
							repeats[0][1]++;
						}
						else
						{
							repeats[0][1] = 1;
							seqPos += 2;
						}
					}
				}

				else if (EventMap[command[0]] == AGENDA_EVENT_DUTY)
				{
					seqPos += 2;
				}

				else if (EventMap[command[0]] == AGENDA_EVENT_SWEEP_LIST)
				{
					seqPos += 3;
				}

				else if (EventMap[command[0]] == AGENDA_EVENT_CALL)
				{
					macros[0] = ReadLE16(&romData[seqPos + 2]);
					macros[1] = seqPos + 4;
					macros[2] = command[1];
					seqPos = macros[0];
					inMacro = 1;
				}

				else if (EventMap[command[0]] == AGENDA_EVENT_WAVEFORM)
				{
					seqPos += 4;
				}

				else if (EventMap[command[0]] == AGENDA_EVENT_TEMPO)
				{
					tempo = (0xFFFF / (command[1] + 1)) / 450;
					ctrlMidPos++;
					valSize = WriteDeltaTime(ctrlMidData, ctrlMidPos, ctrlDelay);
					ctrlDelay = 0;
					ctrlMidPos += valSize;
					WriteBE24(&ctrlMidData[ctrlMidPos], 0xFF5103);
					ctrlMidPos += 3;
					WriteBE24(&ctrlMidData[ctrlMidPos], 60000000 / tempo);
					ctrlMidPos += 2;

					seqPos += 2;
				}

				else if (EventMap[command[0]] == AGENDA_EVENT_TUNING)
				{
					seqPos += 2;
				}

				else if (EventMap[command[0]] == AGENDA_EVENT_TRANSPOSE)
				{
					transpose = (signed char)command[1];
					seqPos += 2;
				}

				else if (EventMap[command[0]] == AGENDA_EVENT_GATE)
				{
					noteDurVal = command[1] & 7;
					if (noteDurVal == 0)
					{
						gate = 0;
					}
					else
					{
						gate = 1;
					}

					seqPos += 2;
				}

				else if (EventMap[command[0]] == AGENDA_EVENT_JUMP)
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

				else if (EventMap[command[0]] == AGENDA_EVENT_FLAG)
				{
					seqPos += 2;
				}

				else if (EventMap[command[0]] == AGENDA_EVENT_RETURN)
				{
					if (macros[2] > 1)
					{
						seqPos = macros[0];
						macros[2]--;
					}
					else
					{
						seqPos = macros[1];
						inMacro = 0;
					}

				}

				else if (EventMap[command[0]] == AGENDA_EVENT_NR50)
				{
					seqPos += 2;
				}

				else if (EventMap[command[0]] == AGENDA_EVENT_VIBRATO)
				{
					seqPos += 5;
				}

				/*Unknown command*/
				else
				{
					seqPos++;
				}
			}
			if (holdNote == 1)
			{
				if (gate == 1)
				{
					noteDur = (curNoteLen / 8) * noteDurVal;
					remDelay = curDelay - noteDur;
					tempPos = WriteNoteEventAltOff(midData, midPos, curNote, curNoteLen, noteDur, firstNote, curTrack, curInst);
					curDelay = remDelay;
					holdNote = 0;
					midPos = tempPos;
				}
				else
				{
					tempPos = WriteNoteEventAltOff(midData, midPos, curNote, curNoteLen, curDelay, firstNote, curTrack, curInst);
					curDelay = 0;
					holdNote = 0;
					midPos = tempPos;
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
		fclose(mid);
	}
}