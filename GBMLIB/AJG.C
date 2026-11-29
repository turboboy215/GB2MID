/*Alberto José González (Bit-Managers)*/
#include <stdio.h>
#include <string.h>
#include <direct.h>
#include <stdlib.h>
#include <stddef.h>
#include "SHARED.H"
#include "AJG.H"

#define bankSize 16384

FILE* rom, * mid;
long bank;
long offset;
long tablePtrLoc;
long tableOffset;
int i, j;
char outfile[1000000];
int songNum;
long seqPtrs[3];
long songPtr;
int chanMask;
long bankAmt;
long apiPtr;
long songTablePtr;
int songTableCnt;
long savedTable;
long slotPtrs[64];
int slotChans[64];
long slotCalls[64][3];
long songSeqs[64][3];
int slotCnt;
int votes;
int bestVotes;
int k2;
long songList[64];
int songCnt;
int dupe;
int mk;
int foundTable;
int astNum;
int tempPtr;
int speedStart;
int repStart;
int drvVers;
int curInst;
int curVol;
int progBank;

const int AJGPopUpPtrs[2] = { 0x59A6, 0x5E43 };
const int AJGCoolBallPtrs[2] = { 0x5B14, 0x5FAB };
const int AJGAstPtrs[13] = { 0x5712, 0x585F, 0x5D42, 0x5E3C, 0x60B8, 0x61FC, 0x654B, 0x66AF, 0x676B, 0x6A95, 0x6E62, 0x76CB, 0x7C65 };
const int AJGPinoPtrs[5] = { 0x4C77, 0x552B, 0x5859, 0x5BF4, 0x6117 };
const int AJGMMPtrs[3] = { 0x66C5, 0x66F4, 0x6738 };

/*Instrument table: INSTR n runs the macro at word [instrBase + 2 * (n + 1)]*/
long instrBase;

/*GM drum notes for the noise channel (edit to taste)*/
/*Bomb Jack drum sequencer values 1-7: noise sequence 1/2/3, then the fixed hits 4-7*/
const int BJDrumNotes[8] = { 0, 36, 38, 42, 46, 42, 44, 37 };
/*Pop Up: NOISE_HIT1, NOISE_HIT2, and the hit fired by INSTR 2/3*/
const int PopUpHit1Note = 42;
const int PopUpHit2Note = 36;
const int PopUpInstrHitNote = 38;
#define DRUM_NOTE_LEN 10	/*MIDI ticks (2 frames)*/
#define DRUM_VELOCITY 100

/*Noise track writer state*/
long drumLastTime;
long drumPendTime;
int drumPendNote;
int drumPending;
int drumFirstNote;

/*Version 3 drum notes, per drum number (index 0 unused). 0 = no note.
Astérix: 1 kick, 2 snare, 3 snare 2, 4-6 hi-hats, 7 open hi-hat, 8 kick 2, 9-10 short hits*/
const int AstDrumNotes[11] = { 0, 36, 38, 40, 42, 42, 44, 46, 35, 39, 37 };
/*Pinocchio: drum 5 is silent, 8 and 9 only change the noise speed*/
const int PinoDrumNotes[10] = { 0, 36, 38, 40, 42, 0, 44, 46, 0, 0 };
/*Metal Masters: as Astérix for 1-8, 9 a longer sweep, 10-11 single hits*/
const int MMDrumNotes[12] = { 0, 36, 38, 40, 42, 42, 44, 46, 35, 49, 39, 37 };
/*Drum tables (drum n at table + 2 * (n - 1)), used to identify CALL_CODE noise routines*/
#define AST_DRUM_TABLE 0x4FB3
#define PINO_DRUM_TABLE 0x44B1
#define MM_DRUM_TABLE 0x5F9D
/*Note for a CALL_CODE routine that isn't (or doesn't call) a drum sound*/
const int CallCodeDefaultNote = 39;

/*Version 4 drum kit (GM notes per drum number; index 0 unused). The kits differ a little from game
to game; the standard one is 1 kick, 2 snare, 3 snare 2, 4-5 hi-hats, 6 pedal hi-hat, 7 open hi-hat,
8 soft hi-hat, 9-10 short hits (loud/soft), 11 short hit. AJGDrumNote adjusts it where a game's drum
table shares routines between slots (the later kits: 3 = 4 hi-hats, 8 = 2 snare, 7 = 9 short hit).*/
const int AJGDrumNotes[15] = { 0, 36, 38, 40, 42, 42, 44, 46, 44, 39, 37, 39, 38, 42, 46 };

/*Metal Masters echo (fields $40-$49)*/
int echoRd[4];
int echoWr[4];
int echoBuf[4][9];
int echoNote[4];

/*Version 3 noise level ($64-$73 drum pattern bytes)*/
int drumLevel;

/*Drum sequencer state (versions 2 and 3)*/
int drumSeqOn;
long drumSeqPat;
int drumSeqPos;
int drumSeqTempo;
long drumSeqNext;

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
unsigned int AJGWriteNoteEventOn(unsigned char* buffer, unsigned int pos, unsigned int note, int length, int delay, int firstNote, int curChan, int inst);
unsigned int AJGWriteNoteEventOff(unsigned char* buffer, unsigned int pos, unsigned int note, int length, int delay, int firstNote, int curChan, int inst);
int AJGWriteDeltaTime(unsigned char* buffer, unsigned int pos, unsigned int value);
void AJGsong2mid(int songNum, long ptr);
void AJGDrumHit(long time, int note);
void AJGDrumFlush(void);
void AJGDrumSeqStep(long time);
int AJGIsRageLine(void);
long AJGFindPlaySong(int* count, long* defInstr);
int AJGDrumNote(int drum);
int AJGIsInstVarLo(long addr);
long AJGScanInstrWrites(long start, int len);
void AJGDrumSeqStepV4(long time);
long AJGFindV4DrumTable(void);
int AJGNoteVelocity(int track);
void AJGApplyHookEnv(int track, long routine);
int AJGCalcVelocity(int vol, int atkByte, int atten);
int AJGIsV4(void);
long AJGFindV4Api(void);
void AJGDrumSeqStepV3(long time);
int AJGV3DrumNote(int drum);
int AJGCallCodeNote(long target);
void AJGEchoStore(int track, int note);
int AJGParseSongRoutine(long ptr);

int AJGWriteDeltaTime(unsigned char* buffer, unsigned int pos, unsigned int value)
{
	unsigned char valSize;
	unsigned char* valData;
	unsigned int tempLen;
	unsigned int curPos;

	valSize = 0;
	tempLen = value;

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

unsigned int AJGWriteNoteEventOn(unsigned char* buffer, unsigned int pos, unsigned int note, int length, int delay, int firstNote, int curChan, int inst)
{
	int deltaValue;
	int midiBank;
	int midiProg;
	int bankChanged;
	unsigned char bankStatus;
	midiBank = inst / 128;
	midiProg = inst % 128;
	bankChanged = (midiBank != progBank);
	deltaValue = AJGWriteDeltaTime(buffer, pos, delay);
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

unsigned int AJGWriteNoteEventOff(unsigned char* buffer, unsigned int pos, unsigned int note, int length, int delay, int firstNote, int curChan, int inst)
{
	int deltaValue;

	deltaValue = AJGWriteDeltaTime(buffer, pos, delay);
	pos += deltaValue;

	if (firstNote == 1)
	{
		if (curChan != 3)
		{
			Write8B(&buffer[pos + 3], 0x90 | curChan);
		}
		else
		{
			Write8B(&buffer[pos + 3], 0x99);
		}
		pos++;
	}

	Write8B(&buffer[pos], note);
	pos++;
	Write8B(&buffer[pos], 0);
	pos++;

	return pos;

}

/*Noise track (track 4, MIDI channel 10): add one drum hit at an absolute time.
The previous hit is cut at DRUM_NOTE_LEN or at this hit, whichever comes first.*/
long drumMidPos;

void AJGDrumHit(long time, int note)
{
	long offTime;
	int savedVol;

	if (note <= 0)
	{
		return;
	}

	if (drumPending == 1)
	{
		offTime = drumPendTime + DRUM_NOTE_LEN;
		if (offTime > time)
		{
			offTime = time;
		}
		drumMidPos = AJGWriteNoteEventOff(multiMidData[3], drumMidPos, drumPendNote, 0, offTime - drumLastTime, 0, 3, 0);
		drumLastTime = offTime;
		drumPending = 0;
	}

	savedVol = curVol;
	/*Version 3: scaled by the noise level from the drum pattern ($64-$73)*/
	curVol = (DRUM_VELOCITY * drumLevel) / 15;
	if (curVol < 1)
	{
		curVol = 1;
	}
	drumMidPos = AJGWriteNoteEventOn(multiMidData[3], drumMidPos, note, 0, time - drumLastTime, drumFirstNote, 3, 0);
	curVol = savedVol;
	drumFirstNote = 0;
	drumLastTime = time;
	drumPending = 1;
	drumPendNote = note;
	drumPendTime = time;
}

void AJGDrumFlush(void)
{
	long offTime;
	if (drumPending == 1)
	{
		offTime = drumPendTime + DRUM_NOTE_LEN;
		drumMidPos = AJGWriteNoteEventOff(multiMidData[3], drumMidPos, drumPendNote, 0, offTime - drumLastTime, 0, 3, 0);
		drumLastTime = offTime;
		drumPending = 0;
	}
}

/*One step of the version 2 drum sequencer (DrumStep, $58DB in Bomb Jack)*/
void AJGDrumSeqStep(long time)
{
	unsigned char value;
	int loops = 0;

	value = romData[drumSeqPat + drumSeqPos];
	drumSeqPos++;
	while (value == 0xFF && loops < 2)
	{
		/*$FF: back to the start and step again at once*/
		drumSeqPos = 0;
		value = romData[drumSeqPat + drumSeqPos];
		drumSeqPos++;
		loops++;
	}
	if (value >= 1 && value <= 7)
	{
		AJGDrumHit(time, BJDrumNotes[value]);
	}
	drumSeqNext = time + (drumSeqTempo * 5);
}

/*Version 4 drum number -> GM note, with the shared-slot adjustments*/
int AJGDrumNote(int drum)
{
	long table;
	long r[15];
	int k;

	table = AJGFindV4DrumTable();
	if (table == 0)
	{
		return AJGDrumNotes[drum];
	}
	for (k = 1; k <= 14; k++)
	{
		r[k] = ReadLE16(&romData[table + (k * 2)]);
	}
	if ((drum == 3 || drum == 4) && r[3] == r[4])
	{
		return 42;
	}
	if (drum == 8 && r[8] == r[2])
	{
		return 38;
	}
	if ((drum == 7 || drum == 9) && r[7] == r[9])
	{
		return 39;
	}
	return AJGDrumNotes[drum];
}

/*Drum number -> GM note for the version 3 and 4 games*/
int AJGV3DrumNote(int drum)
{
	if (AJGIsV4())
	{
		/*Ronaldo and the Rage Wars line have up to 14 drum sounds*/
		if (drum < 1 || drum > 14)
		{
			return 0;
		}
		return AJGDrumNote(drum);
	}

	if (drvVers == AJG_VER_AST && drum >= 1 && drum <= 10)
	{
		return AstDrumNotes[drum];
	}
	else if (drvVers == AJG_VER_PINO && drum >= 1 && drum <= 9)
	{
		return PinoDrumNotes[drum];
	}
	else if (drvVers == AJG_VER_MM && drum >= 1 && drum <= 11)
	{
		return MMDrumNotes[drum];
	}
	return 0;
}

/*One step of the version 3 drum sequencer (DrumStep, $4F65 in Astérix).
Bytes are read on until a drum sound or $00:
$FF back to the start, $32-$34 noise pan, $35 n noise auto-pan (not in Pinocchio),
$64-$73 noise level, $74+ noise speed, anything else = drum sound n*/
void AJGDrumSeqStepV3(long time)
{
	unsigned char value;
	int guard = 0;

	while (guard++ < 64)
	{
		value = romData[drumSeqPat + drumSeqPos];
		drumSeqPos++;

		if (value == 0xFF)
		{
			drumSeqPos = 0;
			if (romData[drumSeqPat] == 0xFF)
			{
				break;
			}
		}
		else if (value == 0x00)
		{
			break;
		}
		else if (value >= 0x32 && value <= 0x34)
		{
			/*Noise pan: read on*/
		}
		else if (value == 0x35 && drvVers != AJG_VER_PINO)
		{
			/*Noise auto-pan n: read on*/
			drumSeqPos++;
		}
		else if (value >= 0x74)
		{
			/*Noise sequence speed: read on*/
		}
		else if (value >= 0x64)
		{
			drumLevel = value - 0x64;
		}
		else
		{
			AJGDrumHit(time, AJGV3DrumNote(value));
			break;
		}
	}
	drumSeqNext = time + (drumSeqTempo * 5);
}

/*One step of the version 4 drum sequencer (DrumStep, $499E in The Smurfs).
Bytes are read on until a drum sound or $00:
$FF back to the start, $32-$34 noise pan, $35 n noise auto-pan, $36 repeat end,
$37-$46 noise level, $47-$5A noise speed, $5B up to the drum tempo bytes: repeat (n = byte - $5A),
tempo bytes (from the first LEN byte, tempo = byte - (LEN - 1)), $01-$31 drum sound n*/
int drumRepCnt;
int drumRepPos;

void AJGDrumSeqStepV4(long time)
{
	unsigned int value;
	int guard = 0;

	while (guard++ < 256)
	{
		value = romData[drumSeqPat + drumSeqPos];
		drumSeqPos++;

		if (value == 0x00)
		{
			break;
		}
		else if (value == 0xFF)
		{
			drumSeqPos = 0;
			if (romData[drumSeqPat] == 0xFF)
			{
				break;
			}
		}
		else if (value >= 0x32 && value <= 0x34)
		{
			/*Noise pan: read on*/
		}
		else if (AJGIsRageLine() && (value == 0x35 || value == 0x36))
		{
			/*Rage Wars line: noise ping-pong on/off (1 byte): read on*/
		}
		else if (value == 0x35)
		{
			/*Noise auto-pan n: read on*/
			drumSeqPos++;
		}
		else if (value == (AJGIsRageLine() ? 0x37 : 0x36))
		{
			/*Repeat end: count - 1, back to the repeat position while not 0*/
			drumRepCnt--;
			if (drumRepCnt > 0)
			{
				drumSeqPos = drumRepPos;
			}
		}
		else if (value >= AJG_STATUS_NOTE_LEN_MIN)
		{
			/*Drum tempo (also reloads the timer)*/
			drumSeqTempo = value - (AJG_STATUS_NOTE_LEN_MIN - 1);
		}
		else if (value >= (AJGIsRageLine() ? 0x5C : 0x5B))
		{
			/*Repeat the following bytes n times (Rage Wars line: $5C-$C7, n = byte - $5B)*/
			drumRepCnt = value - (AJGIsRageLine() ? 0x5B : 0x5A);
			drumRepPos = drumSeqPos;
		}
		else if (value >= (AJGIsRageLine() ? 0x48 : 0x47))
		{
			/*Noise sequence speed: read on*/
		}
		else if (value >= (AJGIsRageLine() ? 0x38 : 0x37))
		{
			drumLevel = value - (AJGIsRageLine() ? 0x38 : 0x37);
		}
		else
		{
			AJGDrumHit(time, AJGV3DrumNote(value));
			break;
		}
	}
	drumSeqNext = time + (drumSeqTempo * 5);
}

/*Version 4 drum table: from DrumStep's "ld a, e / add a / add a, lo / ... adc a, hi"
(drum n at table + 2n)*/
long AJGFindV4DrumTable(void)
{
	long a;
	for (a = bankSize; a < (bankSize * 2) - 8; a++)
	{
		if (romData[a] == 0x7B && romData[a + 1] == 0x87 && romData[a + 2] == 0xC6 && romData[a + 4] == 0x6F && romData[a + 5] == 0xCE)
		{
			return romData[a + 3] | (romData[a + 6] << 8);
		}
	}
	return 0;
}

/*CALL_CODE target -> drum note: a drum routine itself, or a routine that calls/jumps to one
within its first bytes (the "hold" drums); otherwise CallCodeDefaultNote*/
int AJGCallCodeNote(long target)
{
	long table;
	int count;
	int drum;
	long drumAddr;
	long p;

	switch (drvVers)
	{
	case AJG_VER_AST: table = AST_DRUM_TABLE; count = 10; break;
	case AJG_VER_PINO: table = PINO_DRUM_TABLE; count = 9; break;
	case AJG_VER_MM: table = MM_DRUM_TABLE; count = 11; break;
	default:
		if (!AJGIsV4())
		{
			return CallCodeDefaultNote;
		}
		/*Version 4: drum n at table + 2n*/
		table = AJGFindV4DrumTable();
		if (table == 0)
		{
			return CallCodeDefaultNote;
		}
		table += 2;
		count = 14;
		break;
	}

	for (drum = 1; drum <= count; drum++)
	{
		drumAddr = ReadLE16(&romData[table + ((drum - 1) * 2)]);
		if (drumAddr == target)
		{
			return AJGV3DrumNote(drum);
		}
		for (p = target; p < target + 24 && p < (bankSize * 2) - 3; p++)
		{
			if ((romData[p] == 0xCD || romData[p] == 0xC3) && ReadLE16(&romData[p + 1]) == drumAddr)
			{
				return AJGV3DrumNote(drum);
			}
		}
	}
	return CallCodeDefaultNote;
}

/*Metal Masters echo: store a note at the write index, then step both indices down (8 -> 1)*/
void AJGEchoStore(int track, int note)
{
	if (echoWr[track] == 0)
	{
		return;
	}
	echoBuf[track][echoWr[track]] = note;
	echoWr[track]--;
	if (echoWr[track] == 0)
	{
		echoWr[track] = 8;
	}
	echoRd[track]--;
	if (echoRd[track] == 0)
	{
		echoRd[track] = 8;
	}
}

/*Version 4 builds (The Smurfs and later)*/
int AJGIsV4(void)
{
	return (drvVers >= AJG_VER_SMURF1 && drvVers <= AJG_VER_BF);
}

/*Rage Wars line (Turok: Rage Wars/Turok 3, Looney Tunes Collector, Radikal Bikers, Baby Felix):
songs by number through PlaySong, WAVE_SEQ on the Ch3 page, new drum-pattern bytes*/
int AJGIsRageLine(void)
{
	return (drvVers == AJG_VER_TUROKR || drvVers == AJG_VER_RB || drvVers == AJG_VER_BF);
}

/*Rage Wars line PlaySong: "pop af / cp count / ret nc / ld [wCurSong], a / add a / add a, lo / ld l, a / adc a, hi"
Returns the song table and sets the count and the default instrument table (set just before)*/
long AJGFindPlaySong(int* count, long* defInstr)
{
	long a;
	for (a = bankSize; a < bankSize + 0x400; a++)
	{
		if (romData[a] == 0xF1 && romData[a + 1] == 0xFE && romData[a + 3] == 0xD0 && romData[a + 4] == 0xEA && romData[a + 7] == 0x87 && romData[a + 8] == 0xC6 && romData[a + 10] == 0x6F && romData[a + 11] == 0xCE)
		{
			*count = romData[a + 2];
			*defInstr = AJGScanInstrWrites(a - 24, 24);
			return romData[a + 9] | (romData[a + 12] << 8);
		}
	}
	return 0;
}

/*Version 4 song start state, learned from the API table (see main):
StartMusicCh1/2/3 (4 bytes apart in most builds, 14 in Turok and V-Rally),
StopAll and the instrument tables StopAll / StartMusicCh1 set (Sea Battle, Hugo 2, Bugs Bunny / Turok, V-Rally)*/
long smAddr[3];
int smKnown;
long stopAllAddr;
long stopAllTable;
long startMusicTable;

/*wInstrTable in the version 4 builds: The Smurfs/Obelix GB $C19C, Tibet $C142, Spirou/Obelix GBC $C148,
Die Maus/Otto/Sylvester $C151, Prisoners of the Sun/Turok/Hugo 2/Sea Battle $DC48,
Lucky Luke/Smurfs' Nightmare/Bugs Bunny/V-Rally $DB48*/
int AJGIsInstVarLo(long addr)
{
	/*Ronaldo/UEFA 2000 $DC4A; Rage Wars line: Rage Wars/Turok 3/Looney Tunes $D245, Radikal Bikers $D046, Baby Felix $C145*/
	return (addr == 0xC19C || addr == 0xC142 || addr == 0xC148 || addr == 0xC151 || addr == 0xDC48 || addr == 0xDB48 ||
		addr == 0xDC4A || addr == 0xD245 || addr == 0xD046 || addr == 0xC145);
}

/*Find "ld a, lo / ld [wInstrTable], a" and "ld a, hi / ld [wInstrTable + 1], a" in a piece of code; 0 if none*/
long AJGScanInstrWrites(long start, int len)
{
	long p;
	int lo = -1;
	int hi = -1;
	long addr;
	for (p = start; p < start + len && p < (bankSize * 2) - 5; p++)
	{
		if (romData[p] == 0x3E && romData[p + 2] == 0xEA)
		{
			addr = ReadLE16(&romData[p + 3]);
			if (AJGIsInstVarLo(addr))
			{
				lo = romData[p + 1];
			}
			else if (AJGIsInstVarLo(addr - 1))
			{
				hi = romData[p + 1];
			}
		}
	}
	if (lo >= 0 && hi >= 0)
	{
		return lo | (hi << 8);
	}
	return 0;
}

/*Version 4 API jump table: the first run of 10 "jp $4000-$7FFF" entries from the start of the bank
($4000 in The Smurfs and Obelix GB; after the command table, $4048/$404A, in the later builds)*/
long AJGFindV4Api(void)
{
	long a;
	int k;
	int ok;
	for (a = bankSize; a < bankSize + 0x80; a++)
	{
		ok = 1;
		for (k = 0; k < 10; k++)
		{
			if (romData[a + (k * 3)] != 0xC3 || romData[a + (k * 3) + 2] < 0x40 || romData[a + (k * 3) + 2] > 0x7F)
			{
				ok = 0;
				break;
			}
		}
		if (ok == 1)
		{
			return a;
		}
	}
	return 0;
}

/*Walk the song's start routine (as code) and collect:
- the "ld de, order list / call StartMusicChN" pairs (sorted by the StartMusicChN address,
  which is Ch1 < Ch2 < Ch3 in all versions so far; the channels are started in any order)
- the bytes written to wInstrTable (versions 2 and 3)
Returns the number of channels found.*/
int foundChans;
long lastCalls[3];

int AJGParseSongRoutine(long ptr)
{
	long pc = ptr;
	long deVal = 0;
	int deSet = 0;
	int aVal = 0;
	long addr;
	long calls[8];
	long des[8];
	int n = 0;
	int steps = 0;
	int jumps = 0;
	int x, y;
	long t;
	long instrVar = 0;
	int instrLo = -1;
	int instrHi = -1;

	switch (drvVers)
	{
	case AJG_VER_BJ: instrVar = 0xC31F; break;
	case AJG_VER_PINO: instrVar = 0xFF99; break;
	case AJG_VER_AST: instrVar = 0xDB4E; break;
	case AJG_VER_MM: instrVar = 0xC5C8; break;
	default: instrVar = 0; break;
	}

	while (steps < 64 && pc < (bankSize * 2) - 3)
	{
		steps++;
		switch (romData[pc])
		{
		case 0x3E:	/*ld a, n*/
			aVal = romData[pc + 1];
			pc += 2;
			break;
		case 0xAF:	/*xor a*/
			aVal = 0;
			pc++;
			break;
		case 0xEA:	/*ld [nn], a*/
		case 0xE0:	/*ldh [n], a*/
			if (romData[pc] == 0xEA)
			{
				addr = ReadLE16(&romData[pc + 1]);
				pc += 3;
			}
			else
			{
				addr = 0xFF00 | romData[pc + 1];
				pc += 2;
			}
			if (AJGIsV4())
			{
				if (AJGIsInstVarLo(addr))
				{
					instrLo = aVal;
				}
				else if (AJGIsInstVarLo(addr - 1))
				{
					instrHi = aVal;
				}
			}
			else if (instrVar != 0 && addr == instrVar)
			{
				instrLo = aVal;
			}
			else if (instrVar != 0 && addr == instrVar + 1)
			{
				instrHi = aVal;
			}
			break;
		case 0xF0:	/*ldh a, [n]*/
		case 0x20:	/*jr nz*/
		case 0x28:	/*jr z*/
			pc += 2;
			break;
		case 0xA7:	/*and a*/
		case 0xC5: case 0xD5: case 0xE5:	/*push*/
		case 0xC1: case 0xD1: case 0xE1:	/*pop*/
		case 0xF3: case 0xFB:	/*di, ei*/
			pc++;
			break;
		case 0x00:	/*nop*/
		case 0x02:	/*ld [bc], a*/
			pc++;
			break;
		case 0x01:	/*ld bc, nn*/
			pc += 3;
			break;
		case 0x11:	/*ld de, nn*/
			deVal = ReadLE16(&romData[pc + 1]);
			deSet = 1;
			pc += 3;
			break;
		case 0xCD:	/*call nn: a channel start if DE was just loaded*/
			if (deSet == 1 && n < 8)
			{
				des[n] = deVal;
				calls[n] = ReadLE16(&romData[pc + 1]);
				n++;
			}
			deSet = 0;
			pc += 3;
			break;
		case 0xC3:	/*jp nn*/
			if (deSet == 1 && n < 8)
			{
				/*Version 4: the last channel is started with a tail jump (jp StartMusicCh3)*/
				des[n] = deVal;
				calls[n] = ReadLE16(&romData[pc + 1]);
				n++;
				steps = 64;
				break;
			}
			if (jumps++ > 4)
			{
				steps = 64;
				break;
			}
			pc = ReadLE16(&romData[pc + 1]);
			break;
		default:
			if (romData[pc] >= 0x40 && romData[pc] <= 0x7F && romData[pc] != 0x76)
			{
				/*ld r, r' (Sylvester's slot 1 and Hugo 2's dead slots run a few pattern bytes
				as code and fall into song 1's routine)*/
				pc++;
				break;
			}
			/*ret or anything else: stop*/
			steps = 64;
			break;
		}
	}

	if (n > 3)
	{
		n = 3;
	}
	for (x = 0; x < n - 1; x++)
	{
		for (y = 0; y < n - 1 - x; y++)
		{
			if (calls[y] > calls[y + 1])
			{
				t = calls[y]; calls[y] = calls[y + 1]; calls[y + 1] = t;
				t = des[y]; des[y] = des[y + 1]; des[y + 1] = t;
			}
		}
	}
	for (x = 0; x < 3; x++)
	{
		seqPtrs[x] = (x < n) ? des[x] : 0;
	}

	/*Version 4: place each order list by its StartMusicChN address when those are known
	(Prisoners of the Sun song 10 has only Ch2 and Ch3, Sea Battle song 1 only Ch1 and Ch3)*/
	if (n > 0 && AJGIsV4() && smKnown == 1)
	{
		seqPtrs[0] = seqPtrs[1] = seqPtrs[2] = 0;
		for (x = 0; x < n; x++)
		{
			for (y = 0; y < 3; y++)
			{
				if (calls[x] == smAddr[y])
				{
					seqPtrs[y] = des[x];
				}
			}
		}
	}
	/*Otherwise, fewer than 3 channels: take the highest as Ch3 and the routines as 4 bytes apart*/
	else if (n > 0 && n < 3 && AJGIsV4())
	{
		seqPtrs[0] = seqPtrs[1] = seqPtrs[2] = 0;
		for (x = 0; x < n; x++)
		{
			y = 2 - (int)((calls[n - 1] - calls[x]) / 4);
			if (y >= 0 && y <= 2)
			{
				seqPtrs[y] = des[x];
			}
		}
	}

	/*A song that sets no table keeps the previous song's (as the driver does), or gets the one
	StopAll sets (Sea Battle, Hugo 2, Bugs Bunny); in Turok and V-Rally StartMusicChN sets the table last*/
	if (instrLo >= 0 && instrHi >= 0)
	{
		instrBase = instrLo | (instrHi << 8);
	}
	else if (AJGIsV4() && stopAllTable != 0)
	{
		instrBase = stopAllTable;
	}
	if (AJGIsV4() && startMusicTable != 0)
	{
		instrBase = startMusicTable;
	}

	/*Keep the call targets for the song list (main)*/
	for (x = 0; x < 3; x++)
	{
		lastCalls[x] = (x < n) ? calls[x] : 0;
	}

	foundChans = n;
	return n;
}

/*Volume state per channel, for the note velocity*/
int startVols[4];
int atkBytes[4];
int hwModes[4];
int hwEnvs[4];
int attens[4];

/*Note hook state (version 4 NOTE_HOOK, used by Spirou song 3)*/
int hookOn[4];
long hookNote[4];
long hookWait[4];
int hookPrev[4];
int hookCur[4];

/*Velocity of a note on this channel.
Version 4: the pulse channels only use HWENV (no software volume); CH3 uses VOL/VOLENV.*/
int AJGNoteVelocity(int track)
{
	int curVol;
	/*Velocity: version 2 hardware envelope mode uses the NRx2 value,
	otherwise the start volume and attack of VOLENV/VOL; minus ATTEN (version 1)*/
	if ((hwModes[track] == 1 && !AJGIsV4()) || (AJGIsV4() && track < 2))
	{
		if (track == 2)
		{
			/*HWENV on CH3: the value goes to NR32 raw (bits 5-6)*/
			switch ((hwEnvs[track] >> 5) & 3)
			{
			case 0: curVol = 1; break;
			case 1: curVol = 127; break;
			case 2: curVol = 63; break;
			default: curVol = 31; break;
			}
		}
		else if ((hwEnvs[track] & 0x08) && (hwEnvs[track] & 0x07))
		{
			/*Rising envelope: goes up to 15*/
			curVol = AJGCalcVelocity(15, 0, 0);
		}
		else
		{
			curVol = AJGCalcVelocity(hwEnvs[track] >> 4, 0, 0);
		}
	}
	else
	{
		curVol = AJGCalcVelocity(startVols[track], atkBytes[track], attens[track]);
		if (track == 2)
		{
			/*CH3 only has 4 levels (Ch3VolTable): 0-3 mute, 4-7 25%, 8-11 50%, 12-15 100%*/
			switch ((curVol - 7) / 8 / 4)
			{
			case 0: curVol = 1; break;
			case 1: curVol = 31; break;
			case 2: curVol = 63; break;
			default: curVol = 127; break;
			}
		}
	}

	return curVol;
}

/*Hook routines in Spirou are "ld bc, env / jp SetVolEnvBC": take the 4 envelope bytes
(start volume, attack, decay, rates) as a VOLENV*/
void AJGApplyHookEnv(int track, long routine)
{
	long env;
	if (routine >= bankSize && routine < (bankSize * 2) - 6 && romData[routine] == 0x01 && romData[routine + 3] == 0xC3)
	{
		env = ReadLE16(&romData[routine + 1]);
		if (env >= bankSize && env < (bankSize * 2) - 4)
		{
			startVols[track] = romData[env] & 0x0F;
			atkBytes[track] = romData[env + 1];
		}
	}
}

/*Velocity from the start volume plus the attack (VOLENV), minus ATTEN*/
int AJGCalcVelocity(int vol, int atkByte, int atten)
{
	int peak;
	peak = vol + (atkByte & 0x0F) * (atkByte >> 4);
	if (peak > 15)
	{
		peak = 15;
	}
	peak -= atten;
	if (peak < 1)
	{
		return 1;
	}
	return (peak * 8) + 7;
}

void AJGProc(int bank, char parameters[4][100])
{
	drvVers = AJG_VER_POPUP;
	curInst = 0;
	curVol = 120;
	foundTable = 0;
	progBank = 0;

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


	if (drvVers == AJG_VER_POPUP)
	{
		songNum = 1;
		while (songNum <= 2)
		{
			songPtr = AJGPopUpPtrs[songNum - 1];
			printf("Song %i: 0x%04X\n", songNum, songPtr);
			AJGsong2mid(songNum, songPtr);
			songNum++;
		}
	}

	else if (drvVers == AJG_VER_POPUPU)
	{
		songNum = 1;
		while (songNum <= 2)
		{
			songPtr = AJGCoolBallPtrs[songNum - 1];
			printf("Song %i: 0x%04X\n", songNum, songPtr);
			AJGsong2mid(songNum, songPtr);
			songNum++;
		}
	}

	else if (drvVers == AJG_VER_BJ)
	{
		offset = 0x60F2;
		songNum = 1;
		while (songNum <= 3)
		{
			songPtr = ReadLE16(&romData[offset + 1]);
			printf("Song %i: 0x%04X\n", songNum, songPtr);
			AJGsong2mid(songNum, songPtr);
			offset += 3;
			songNum++;
		}
		songPtr = 0x60FE;
		printf("Song %i: 0x%04X\n", songNum, songPtr);
		AJGsong2mid(songNum, songPtr);
		songNum++;
		songPtr = 0x743E;
		printf("Song %i: 0x%04X\n", songNum, songPtr);
		AJGsong2mid(songNum, songPtr);
	}

	else if (drvVers == AJG_VER_PINO)
	{
		songNum = 1;
		while (songNum <= 5)
		{
			songPtr = AJGPinoPtrs[songNum - 1];
			printf("Song %i: 0x%04X\n", songNum, songPtr);
			AJGsong2mid(songNum, songPtr);
			songNum++;
		}
	}

	else if (drvVers == AJG_VER_AST)
	{
		songNum = 1;
		while (songNum <= 13)
		{
			songPtr = AJGAstPtrs[songNum - 1];
			printf("Song %i: 0x%04X\n", songNum, songPtr);
			AJGsong2mid(songNum, songPtr);
			songNum++;
		}
	}

	else if (drvVers == AJG_VER_MM)
	{
		songNum = 1;
		while (songNum <= 3)
		{
			songPtr = AJGMMPtrs[songNum - 1];
			printf("Song %i: 0x%04X\n", songNum, songPtr);
			AJGsong2mid(songNum, songPtr);
			songNum++;
		}
	}

	else if (AJGIsV4())
	{
		/*Version 4: the API jump table (at $4000, or after the command table) has 8 entries,
		then the song slots (Prisoners of the Sun: one more entry, PlayCh1Tone, first), then
		PlaySfxNow. A slot is a song if its routine starts channels; duplicate slots
		(Prisoners of the Sun: 1, 15-17) are converted once.*/
		smKnown = 0;
		stopAllTable = 0;
		startMusicTable = 0;
		slotCnt = 0;
		songTablePtr = 0;
		apiPtr = 0;
		if (AJGIsRageLine())
		{
			/*Rage Wars line: songs are started by number (PlaySong) from a song table;
			PlaySong sets a default instrument table, which the songs may replace*/
			songTablePtr = AJGFindPlaySong(&songTableCnt, &stopAllTable);
			if (songTablePtr != 0)
			{
				printf("Song table: 0x%04X (%i songs), default instrument table 0x%04X\n", songTablePtr, songTableCnt, stopAllTable);
				for (mk = 0; mk < songTableCnt && mk < 64; mk++)
				{
					slotPtrs[slotCnt] = ReadLE16(&romData[songTablePtr + (mk * 2)]);
					slotCnt++;
				}
			}
		}
		else
		{
			apiPtr = AJGFindV4Api();
			if (apiPtr != 0)
			{
				stopAllAddr = ReadLE16(&romData[apiPtr + (3 * 3) + 1]);
				offset = apiPtr + (8 * 3);
				while (romData[offset] == 0xC3 && offset < (bankSize * 2) - 3 && slotCnt < 64)
				{
					slotPtrs[slotCnt] = ReadLE16(&romData[offset + 1]);
					slotCnt++;
					offset += 3;
				}
			}
		}
		if (slotCnt == 0)
		{
			printf("ERROR: no song table / API jump table found in this bank!\n");
		}
		else
		{
			/*Pass 1: walk every song slot. StartMusicCh1/2/3 are the call targets most
			song routines share (taken from the routines that start 3 channels).*/
			savedTable = stopAllTable;
			stopAllTable = 0;
			for (mk = 0; mk < slotCnt; mk++)
			{
				slotChans[mk] = AJGParseSongRoutine(slotPtrs[mk]);
				for (k2 = 0; k2 < 3; k2++)
				{
					slotCalls[mk][k2] = lastCalls[k2];
				}
			}
			stopAllTable = savedTable;
			bestVotes = 0;
			for (mk = 0; mk < slotCnt; mk++)
			{
				if (slotChans[mk] == 3)
				{
					votes = 0;
					for (k2 = 0; k2 < slotCnt; k2++)
					{
						if (slotChans[k2] == 3 && slotCalls[k2][0] == slotCalls[mk][0] && slotCalls[k2][1] == slotCalls[mk][1] && slotCalls[k2][2] == slotCalls[mk][2])
						{
							votes++;
						}
					}
					if (votes > bestVotes)
					{
						bestVotes = votes;
						smAddr[0] = slotCalls[mk][0];
						smAddr[1] = slotCalls[mk][1];
						smAddr[2] = slotCalls[mk][2];
						smKnown = 1;
					}
				}
			}
			if (smKnown == 1)
			{
				printf("StartMusicCh1/2/3: 0x%04X 0x%04X 0x%04X\n", smAddr[0], smAddr[1], smAddr[2]);
				startMusicTable = AJGScanInstrWrites(smAddr[0], 12);
			}
			if (apiPtr != 0)
			{
				stopAllTable = AJGScanInstrWrites(stopAllAddr, 40);
			}
			if (stopAllTable != 0 && apiPtr != 0)
			{
				printf("StopAll (0x%04X) sets instrument table 0x%04X\n", stopAllAddr, stopAllTable);
			}
			if (startMusicTable != 0)
			{
				printf("StartMusicChN sets instrument table 0x%04X\n", startMusicTable);
			}

			/*Pass 2: a slot is a song if every channel it starts goes through StartMusicCh1/2/3
			(this skips the other API entries, PlayCh1Tone, the V-Rally engine entries and dead
			slots that jump into data). Slots that start the same order lists are one song
			(Prisoners of the Sun, Die Maus, Sylvester: song 1 in several slots).*/
			songNum = 1;
			songCnt = 0;
			for (mk = 0; mk < slotCnt; mk++)
			{
				if (slotChans[mk] < 1 || smKnown == 0)
				{
					continue;
				}
				dupe = 0;
				for (k2 = 0; k2 < slotChans[mk]; k2++)
				{
					if (slotCalls[mk][k2] != smAddr[0] && slotCalls[mk][k2] != smAddr[1] && slotCalls[mk][k2] != smAddr[2])
					{
						dupe = 1;
					}
				}
				if (dupe == 1)
				{
					continue;
				}
				AJGParseSongRoutine(slotPtrs[mk]);
				for (k2 = 0; k2 < songCnt; k2++)
				{
					if (songSeqs[k2][0] == seqPtrs[0] && songSeqs[k2][1] == seqPtrs[1] && songSeqs[k2][2] == seqPtrs[2])
					{
						dupe = 1;
					}
				}
				if (dupe == 0 && songCnt < 64)
				{
					songSeqs[songCnt][0] = seqPtrs[0];
					songSeqs[songCnt][1] = seqPtrs[1];
					songSeqs[songCnt][2] = seqPtrs[2];
					songList[songCnt++] = slotPtrs[mk];
				}
			}

			/*The Smurfs: two jingles outside the API table*/
			if (drvVers == AJG_VER_SMURF1)
			{
				songList[songCnt++] = 0x7DF3;
				songList[songCnt++] = 0x7ECD;
			}

			instrBase = 0;
			for (mk = 0; mk < songCnt; mk++)
			{
				songPtr = songList[mk];
				printf("Song %i: 0x%04X\n", songNum, songPtr);
				AJGsong2mid(songNum, songPtr);
				songNum++;
			}
		}
	}

	free(romData);

}

/*Convert the song data to MIDI*/
void AJGsong2mid(int songNum, long ptr)
{
	static const char* TRK_NAMES[4] = { "Square 1", "Square 2", "Wave", "Noise" };
	unsigned char command[4];
	int curTrack = 0;
	int curNote = 0;
	int tempNote = 0;
	unsigned int curNotes[4];
	int curNoteLen = 0;
	int curNoteLens[4];
	int curNoteLenTab;
	int curDelay = 0;
	int curDelays[4];
	int ctrlDelay = 0;
	int masterDelay = 0;
	int masterDelays[4];
	int octave = 4;
	int octaves[4];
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
	int inMacros[4];
	int macros[4][2];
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
	int inInstrs[4];
	long instrRets[4];
	long instrPtr;
	long startCalls[3];
	long startDEs[3];
	long tempCall;
	long tempDE;
	long repeats[4][2];
	int chOrder;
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
	int pitchBend[4];
	long patStarts[4];
	long gotoSeen[4][16];
	int gotoCnt[4];
	int gotoLoop;
	unsigned char lowNibble = 0;
	unsigned char highNibble = 0;
	long framePtr;

	for (curTrack = 0; curTrack < trackCnt; curTrack++)
	{
		midPosM[curTrack] = 0;
	}

	midLength = 0x10000;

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

	for (j = 0; j < 4; j++)
	{
		macros[j][0] = 0;
		macros[j][1] = 0;
		repeats[j][0] = 0;
		repeats[j][1] = 0;
	}

	sprintf(outfile, "song%d.mid", songNum);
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
		AJGWriteDeltaTime(ctrlMidData, ctrlMidPos, 0);
		ctrlMidPos++;
		WriteBE16(&ctrlMidData[ctrlMidPos], 0xFF03);
		Write8B(&ctrlMidData[ctrlMidPos + 2], 0);
		ctrlMidPos += 2;

		/*Set initial tempo*/
		AJGWriteDeltaTime(ctrlMidData, ctrlMidPos, 0);
		ctrlMidPos++;
		WriteBE32(&ctrlMidData[ctrlMidPos], 0xFF5103);
		ctrlMidPos += 4;

		if (drvVers == AJG_VER_PINO)
		{
			/*Pinocchio ticks from the timer at 53.89 Hz (24 ticks per quarter note)*/
			WriteBE24(&ctrlMidData[ctrlMidPos], 445352);
		}
		else
		{
			WriteBE24(&ctrlMidData[ctrlMidPos], 60000000 / tempo);
		}
		ctrlMidPos += 3;

		/*Set time signature*/
		AJGWriteDeltaTime(ctrlMidData, ctrlMidPos, 0);
		ctrlMidPos++;
		WriteBE24(&ctrlMidData[ctrlMidPos], 0xFF5804);
		ctrlMidPos += 3;
		WriteBE32(&ctrlMidData[ctrlMidPos], 0x04021808);
		ctrlMidPos += 4;

		/*Set key signature*/
		AJGWriteDeltaTime(ctrlMidData, ctrlMidPos, 0);
		ctrlMidPos++;
		WriteBE24(&ctrlMidData[ctrlMidPos], 0xFF5902);
		ctrlMidPos += 4;

		switch (drvVers)
		{
		case AJG_VER_POPUP:
			/*Fall-through*/
		default:
			AJG_STATUS_NOTE_MIN = 0x00;
			AJG_STATUS_NOTE_MAX = 0x5F;
			AJG_STATUS_PROG_CHANGE_MIN = 0x80;
			AJG_STATUS_PROG_CHANGE_MAX = 0x99;
			AJG_STATUS_SFX_MIN = 0x9A;
			AJG_STATUS_SFX_MAX = 0xAF;
			AJG_STATUS_ARP_MIN = 0xB0;
			AJG_STATUS_ARP_MAX = 0xBE;
			AJG_STATUS_VOL_MIN = 0xBF;
			AJG_STATUS_VOL_MAX = 0xCE;
			AJG_STATUS_VOLENV_MIN = 0xCF;
			AJG_STATUS_VOLENV_MAX = 0xDE;
			AJG_STATUS_NOTE_LEN_MIN = 0xDF;
			AJG_STATUS_NOTE_LEN_MAX = 0xFF;
			EventMap[0x60] = AJG_EVENT_GLIDE_ON;
			EventMap[0x61] = AJG_EVENT_RELEASE;
			EventMap[0x62] = AJG_EVENT_ARP_OFF;
			EventMap[0x63] = AJG_EVENT_SLIDE;
			EventMap[0x64] = AJG_EVENT_BEND_ON;
			EventMap[0x65] = AJG_EVENT_BEND_OFF;
			EventMap[0x66] = AJG_EVENT_VIBRATO_ON;
			EventMap[0x67] = AJG_EVENT_VIBRATO_OFF;
			EventMap[0x68] = AJG_EVENT_MASK_A;
			EventMap[0x69] = AJG_EVENT_MASK_B;
			EventMap[0x6A] = AJG_EVENT_MASK_AB;
			EventMap[0x6B] = AJG_EVENT_TIE;
			EventMap[0x6C] = AJG_EVENT_REST;
			EventMap[0x6D] = AJG_EVENT_STOP_ALL;
			EventMap[0x6E] = AJG_EVENT_CHORUS_ON;
			EventMap[0x6F] = AJG_EVENT_CHORUS_OFF;
			EventMap[0x70] = AJG_EVENT_STOP;
			EventMap[0x71] = AJG_EVENT_GLIDE_OFF;
			EventMap[0x72] = AJG_EVENT_GLOBAL_TRANSPOSE;
			EventMap[0x73] = AJG_EVENT_NEXT;
			EventMap[0x74] = AJG_EVENT_ORDER_JUMP;
			EventMap[0x75] = AJG_EVENT_ATTEN;
			EventMap[0x76] = AJG_EVENT_NOTE_LEN_ABS;
			EventMap[0x77] = AJG_EVENT_NOTE_OFF;
			EventMap[0x78] = AJG_EVENT_NOISE_HIT1;
			EventMap[0x79] = AJG_EVENT_PAN_LR;
			EventMap[0x7A] = AJG_EVENT_PAN_R;
			EventMap[0x7B] = AJG_EVENT_PAN_L;
			EventMap[0x7C] = AJG_EVENT_DUTY1;
			EventMap[0x7D] = AJG_EVENT_DUTY2;
			EventMap[0x7E] = AJG_EVENT_DUTY3;
			EventMap[0x7F] = AJG_EVENT_NOISE_HIT2;
			for (j = 0x80; j <= 0x99; j++)
			{
				EventMap[j] = AJG_EVENT_PROG_CHANGE;
			}
			for (j = 0x9A; j <= 0xAF; j++)
			{
				EventMap[j] = AJG_EVENT_SFX;
			}
			for (j = 0xB0; j <= 0xBE; j++)
			{
				EventMap[j] = AJG_EVENT_ARP;
			}
			for (j = 0xBF; j <= 0xCE; j++)
			{
				EventMap[j] = AJG_EVENT_VOL;
			}
			for (j = 0xCF; j <= 0xDE; j++)
			{
				EventMap[j] = AJG_EVENT_VOLENV;
			}
			for (j = 0xDF; j <= 0xFF; j++)
			{
				EventMap[j] = AJG_EVENT_NOTE_LEN;
			}
			break;
		case AJG_VER_POPUPU:
			AJG_STATUS_NOTE_MIN = 0x00;
			AJG_STATUS_NOTE_MAX = 0x5F;
			AJG_STATUS_PROG_CHANGE_MIN = 0x7E;
			AJG_STATUS_PROG_CHANGE_MAX = 0x97;
			AJG_STATUS_SFX_MIN = 0x99;
			AJG_STATUS_SFX_MAX = 0xAD;
			AJG_STATUS_ARP_MIN = 0xAE;
			AJG_STATUS_ARP_MAX = 0xBC;
			AJG_STATUS_VOL_MIN = 0xBD;
			AJG_STATUS_VOL_MAX = 0xCC;
			AJG_STATUS_VOLENV_MIN = 0xCD;
			AJG_STATUS_VOLENV_MAX = 0xDC;
			AJG_STATUS_NOTE_LEN_MIN = 0xDD;
			AJG_STATUS_NOTE_LEN_MAX = 0xFF;
			EventMap[0x60] = AJG_EVENT_GLIDE_ON;
			EventMap[0x61] = AJG_EVENT_RELEASE;
			EventMap[0x62] = AJG_EVENT_ARP_OFF;
			EventMap[0x63] = AJG_EVENT_SLIDE;
			EventMap[0x64] = AJG_EVENT_BEND_ON;
			EventMap[0x65] = AJG_EVENT_BEND_OFF;
			EventMap[0x66] = AJG_EVENT_VIBRATO_ON;
			EventMap[0x67] = AJG_EVENT_VIBRATO_OFF;
			EventMap[0x68] = AJG_EVENT_MASK_A;
			EventMap[0x69] = AJG_EVENT_MASK_B;
			EventMap[0x6A] = AJG_EVENT_MASK_AB;
			EventMap[0x6B] = AJG_EVENT_TIE;
			EventMap[0x6C] = AJG_EVENT_REST;
			EventMap[0x6D] = AJG_EVENT_STOP_ALL;
			EventMap[0x6E] = AJG_EVENT_STOP;
			EventMap[0x6F] = AJG_EVENT_GLIDE_OFF;
			EventMap[0x70] = AJG_EVENT_GLOBAL_TRANSPOSE;
			EventMap[0x71] = AJG_EVENT_NEXT;
			EventMap[0x72] = AJG_EVENT_ORDER_JUMP;
			EventMap[0x73] = AJG_EVENT_ATTEN;
			EventMap[0x74] = AJG_EVENT_NOTE_LEN_ABS;
			EventMap[0x75] = AJG_EVENT_NOTE_OFF;
			EventMap[0x76] = AJG_EVENT_NOISE_HIT1;
			EventMap[0x77] = AJG_EVENT_PAN_LR;
			EventMap[0x78] = AJG_EVENT_PAN_R;
			EventMap[0x79] = AJG_EVENT_PAN_L;
			EventMap[0x7A] = AJG_EVENT_DUTY1;
			EventMap[0x7B] = AJG_EVENT_DUTY2;
			EventMap[0x7C] = AJG_EVENT_DUTY3;
			EventMap[0x7D] = AJG_EVENT_NOISE_HIT2;
			for (j = 0x7E; j <= 0x97; j++)
			{
				EventMap[j] = AJG_EVENT_PROG_CHANGE;
			}
			for (j = 0x98; j <= 0xAD; j++)
			{
				EventMap[j] = AJG_EVENT_SFX;
			}
			for (j = 0xAE; j <= 0xBC; j++)
			{
				EventMap[j] = AJG_EVENT_ARP;
			}
			for (j = 0xBD; j <= 0xCC; j++)
			{
				EventMap[j] = AJG_EVENT_VOL;
			}
			for (j = 0xCD; j <= 0xDC; j++)
			{
				EventMap[j] = AJG_EVENT_VOLENV;
			}
			for (j = 0xDD; j <= 0xFF; j++)
			{
				EventMap[j] = AJG_EVENT_NOTE_LEN;
			}
			break;
		case AJG_VER_BJ:
			AJG_STATUS_NOTE_MIN = 0x00;
			AJG_STATUS_NOTE_MAX = 0x5F;
			AJG_STATUS_PROG_CHANGE_MIN = 0x7E;
			AJG_STATUS_PROG_CHANGE_MAX = 0x97;
			AJG_STATUS_ARP_MIN = 0x98;
			AJG_STATUS_ARP_MAX = 0xA6;
			AJG_STATUS_VOL_MIN = 0xA7;
			AJG_STATUS_VOL_MAX = 0xB6;
			AJG_STATUS_VOLENV_MIN = 0xB7;
			AJG_STATUS_VOLENV_MAX = 0xC6;
			AJG_STATUS_NOTE_LEN_MIN = 0xC7;
			AJG_STATUS_NOTE_LEN_MAX = 0xFF;
			EventMap[0x60] = AJG_EVENT_GLIDE_ON;
			EventMap[0x61] = AJG_EVENT_TIE;
			EventMap[0x62] = AJG_EVENT_VIBRATO_ON;
			EventMap[0x63] = AJG_EVENT_TIE;
			EventMap[0x64] = AJG_EVENT_REST;
			EventMap[0x65] = AJG_EVENT_STOP_ALL;
			EventMap[0x66] = AJG_EVENT_STOP;
			EventMap[0x67] = AJG_EVENT_GLOBAL_TRANSPOSE;
			EventMap[0x68] = AJG_EVENT_NEXT;
			EventMap[0x69] = AJG_EVENT_ORDER_JUMP;
			EventMap[0x6A] = AJG_EVENT_NOTE_LEN_ABS;
			EventMap[0x6B] = AJG_EVENT_DRUMS;
			EventMap[0x6C] = AJG_EVENT_PAN_LR;
			EventMap[0x6D] = AJG_EVENT_PAN_R;
			EventMap[0x6E] = AJG_EVENT_PAN_L;
			EventMap[0x6F] = AJG_EVENT_DUTY1;
			EventMap[0x70] = AJG_EVENT_DUTY2;
			EventMap[0x71] = AJG_EVENT_DUTY3;
			EventMap[0x72] = AJG_EVENT_HWENV;
			EventMap[0x73] = AJG_EVENT_AUTOPAN;
			EventMap[0x74] = AJG_EVENT_AUTODUTY;
			EventMap[0x75] = AJG_EVENT_WAVEFORM;
			EventMap[0x76] = AJG_EVENT_LOCAL_TRANSPOSE;
			EventMap[0x77] = AJG_EVENT_RELEASE;
			EventMap[0x78] = AJG_EVENT_ARP_OFF;
			EventMap[0x79] = AJG_EVENT_PAT_GOTO;
			EventMap[0x7A] = AJG_EVENT_PAT_CALL;
			EventMap[0x7B] = AJG_EVENT_NOISE_SEQ2;
			EventMap[0x7C] = AJG_EVENT_NOISE_SEQ3;
			EventMap[0x7D] = AJG_EVENT_NOISE_HIT7;
			for (j = 0x7E; j <= 0x97; j++)
			{
				EventMap[j] = AJG_EVENT_PROG_CHANGE;
			}
			for (j = 0x98; j <= 0xA6; j++)
			{
				EventMap[j] = AJG_EVENT_ARP;
			}
			for (j = 0xA7; j <= 0xB6; j++)
			{
				EventMap[j] = AJG_EVENT_VOL;
			}
			for (j = 0xB7; j <= 0xC6; j++)
			{
				EventMap[j] = AJG_EVENT_VOLENV;
			}
			for (j = 0xC7; j <= 0xFF; j++)
			{
				EventMap[j] = AJG_EVENT_NOTE_LEN;
			}
			break;
		case AJG_VER_PINO:
			AJG_STATUS_NOTE_MIN = 0x00;
			AJG_STATUS_NOTE_MAX = 0x5F;
			AJG_STATUS_PROG_CHANGE_MIN = 0x84;
			AJG_STATUS_PROG_CHANGE_MAX = 0x9D;
			AJG_STATUS_ARP_MIN = 0x9E;
			AJG_STATUS_ARP_MAX = 0xAC;
			AJG_STATUS_VOL_MIN = 0xAD;
			AJG_STATUS_VOL_MAX = 0xBC;
			AJG_STATUS_VOLENV_MIN = 0xBD;
			AJG_STATUS_VOLENV_MAX = 0xCC;
			AJG_STATUS_NOTE_LEN_MIN = 0xCD;
			AJG_STATUS_NOTE_LEN_MAX = 0xFF;
			EventMap[0x60] = AJG_EVENT_GLIDE_ON;
			EventMap[0x61] = AJG_EVENT_GLIDE_OFF;
			EventMap[0x62] = AJG_EVENT_TIE2;
			EventMap[0x63] = AJG_EVENT_VIBRATO_ON;
			EventMap[0x64] = AJG_EVENT_VIBRATO_OFF;
			EventMap[0x65] = AJG_EVENT_TIE;
			EventMap[0x66] = AJG_EVENT_REST;
			EventMap[0x67] = AJG_EVENT_STOP_ALL;
			EventMap[0x68] = AJG_EVENT_STOP;
			EventMap[0x69] = AJG_EVENT_GLOBAL_TRANSPOSE;
			EventMap[0x6A] = AJG_EVENT_NEXT;
			EventMap[0x6B] = AJG_EVENT_ORDER_JUMP;
			EventMap[0x6C] = AJG_EVENT_NOTE_LEN_ABS;
			EventMap[0x6D] = AJG_EVENT_DRUMS_ON;
			EventMap[0x6E] = AJG_EVENT_DRUMS_OFF;
			EventMap[0x6F] = AJG_EVENT_PAN_LR;
			EventMap[0x70] = AJG_EVENT_PAN_R;
			EventMap[0x71] = AJG_EVENT_PAN_L;
			EventMap[0x72] = AJG_EVENT_DUTY1;
			EventMap[0x73] = AJG_EVENT_DUTY2;
			EventMap[0x74] = AJG_EVENT_DUTY3;
			EventMap[0x75] = AJG_EVENT_HWENV;
			EventMap[0x76] = AJG_EVENT_AUTOPAN;
			EventMap[0x77] = AJG_EVENT_AUTODUTY;
			EventMap[0x78] = AJG_EVENT_FADE_ON;
			EventMap[0x79] = AJG_EVENT_FADE_OFF;
			EventMap[0x7A] = AJG_EVENT_WAVEFORM;
			EventMap[0x7B] = AJG_EVENT_BEND_ON;
			EventMap[0x7C] = AJG_EVENT_BEND_OFF;
			EventMap[0x7D] = AJG_EVENT_LOCAL_TRANSPOSE;
			EventMap[0x7E] = AJG_EVENT_RELEASE;
			EventMap[0x7F] = AJG_EVENT_ARP_OFF;
			EventMap[0x80] = AJG_EVENT_PAT_GOTO;
			EventMap[0x81] = AJG_EVENT_PAT_CALL;
			EventMap[0x82] = AJG_EVENT_CALL_CODE;
			EventMap[0x83] = AJG_EVENT_ENV_DIV;
			for (j = 0x84; j <= 0x9D; j++)
			{
				EventMap[j] = AJG_EVENT_PROG_CHANGE;
			}
			for (j = 0x9E; j <= 0xAC; j++)
			{
				EventMap[j] = AJG_EVENT_ARP;
			}
			for (j = 0xAD; j <= 0xBC; j++)
			{
				EventMap[j] = AJG_EVENT_VOL;
			}
			for (j = 0xBD; j <= 0xCC; j++)
			{
				EventMap[j] = AJG_EVENT_VOLENV;
			}
			for (j = 0xCD; j <= 0xFF; j++)
			{
				EventMap[j] = AJG_EVENT_NOTE_LEN;
			}
			break;
		case AJG_VER_AST:
			AJG_STATUS_NOTE_MIN = 0x00;
			AJG_STATUS_NOTE_MAX = 0x5F;
			AJG_STATUS_PROG_CHANGE_MIN = 0x85;
			AJG_STATUS_PROG_CHANGE_MAX = 0x9D;
			AJG_STATUS_ARP_MIN = 0x9E;
			AJG_STATUS_ARP_MAX = 0xAC;
			AJG_STATUS_VOL_MIN = 0xAD;
			AJG_STATUS_VOL_MAX = 0xBC;
			AJG_STATUS_VOLENV_MIN = 0xBD;
			AJG_STATUS_VOLENV_MAX = 0xCC;
			AJG_STATUS_NOTE_LEN_MIN = 0xCD;
			AJG_STATUS_NOTE_LEN_MAX = 0xFF;
			EventMap[0x60] = AJG_EVENT_GLIDE_ON;
			EventMap[0x61] = AJG_EVENT_GLIDE_OFF;
			EventMap[0x62] = AJG_EVENT_TIE2;
			EventMap[0x63] = AJG_EVENT_VIBRATO_ON;
			EventMap[0x64] = AJG_EVENT_VIBRATO_OFF;
			EventMap[0x65] = AJG_EVENT_TIE;
			EventMap[0x66] = AJG_EVENT_REST;
			EventMap[0x67] = AJG_EVENT_STOP_ALL;
			EventMap[0x68] = AJG_EVENT_STOP;
			EventMap[0x69] = AJG_EVENT_GLOBAL_TRANSPOSE;
			EventMap[0x6A] = AJG_EVENT_NEXT;
			EventMap[0x6B] = AJG_EVENT_ORDER_JUMP;
			EventMap[0x6C] = AJG_EVENT_NOTE_LEN_ABS;
			EventMap[0x6D] = AJG_EVENT_DRUMS_ON;
			EventMap[0x6E] = AJG_EVENT_DRUMS_OFF;
			EventMap[0x6F] = AJG_EVENT_PAN_LR;
			EventMap[0x70] = AJG_EVENT_PAN_R;
			EventMap[0x71] = AJG_EVENT_PAN_L;
			EventMap[0x72] = AJG_EVENT_DUTY1;
			EventMap[0x73] = AJG_EVENT_DUTY2;
			EventMap[0x74] = AJG_EVENT_DUTY3;
			EventMap[0x75] = AJG_EVENT_HWENV;
			EventMap[0x76] = AJG_EVENT_AUTOPAN;
			EventMap[0x77] = AJG_EVENT_AUTODUTY;
			EventMap[0x78] = AJG_EVENT_FADE_ON;
			EventMap[0x79] = AJG_EVENT_FADE_OFF;
			EventMap[0x7A] = AJG_EVENT_WAVEFORM;
			EventMap[0x7B] = AJG_EVENT_BEND_ON;
			EventMap[0x7C] = AJG_EVENT_BEND_OFF;
			EventMap[0x7D] = AJG_EVENT_LOCAL_TRANSPOSE;
			EventMap[0x7E] = AJG_EVENT_RELEASE;
			EventMap[0x7F] = AJG_EVENT_ARP_OFF;
			EventMap[0x80] = AJG_EVENT_PAT_GOTO;
			EventMap[0x81] = AJG_EVENT_PAT_CALL;
			EventMap[0x82] = AJG_EVENT_CALL_CODE;
			EventMap[0x83] = AJG_EVENT_ENV_DIV;
			EventMap[0x84] = AJG_EVENT_NOTE_PAN;
			for (j = 0x85; j <= 0x9D; j++)
			{
				EventMap[j] = AJG_EVENT_PROG_CHANGE;
			}
			for (j = 0x9E; j <= 0xAC; j++)
			{
				EventMap[j] = AJG_EVENT_ARP;
			}
			for (j = 0xAD; j <= 0xBC; j++)
			{
				EventMap[j] = AJG_EVENT_VOL;
			}
			for (j = 0xBD; j <= 0xCC; j++)
			{
				EventMap[j] = AJG_EVENT_VOLENV;
			}
			for (j = 0xCD; j <= 0xFF; j++)
			{
				EventMap[j] = AJG_EVENT_NOTE_LEN;
			}
			break;
		case AJG_VER_MM:
			AJG_STATUS_NOTE_MIN = 0x00;
			AJG_STATUS_NOTE_MAX = 0x5D;
			AJG_STATUS_PROG_CHANGE_MIN = 0x85;
			AJG_STATUS_PROG_CHANGE_MAX = 0x9D;
			AJG_STATUS_ARP_MIN = 0x9E;
			AJG_STATUS_ARP_MAX = 0xAC;
			AJG_STATUS_VOL_MIN = 0xAD;
			AJG_STATUS_VOL_MAX = 0xBC;
			AJG_STATUS_VOLENV_MIN = 0xBD;
			AJG_STATUS_VOLENV_MAX = 0xCC;
			AJG_STATUS_NOTE_LEN_MIN = 0xCD;
			AJG_STATUS_NOTE_LEN_MAX = 0xFF;
			EventMap[0x5E] = AJG_EVENT_GLIDE_ON;
			EventMap[0x5F] = AJG_EVENT_GLIDE_OFF;
			EventMap[0x60] = AJG_EVENT_TIE2;
			EventMap[0x61] = AJG_EVENT_VIBRATO_ON;
			EventMap[0x62] = AJG_EVENT_VIBRATO_OFF;
			EventMap[0x63] = AJG_EVENT_TIE;
			EventMap[0x64] = AJG_EVENT_REST;
			EventMap[0x65] = AJG_EVENT_STOP_ALL;
			EventMap[0x66] = AJG_EVENT_STOP;
			EventMap[0x67] = AJG_EVENT_GLOBAL_TRANSPOSE;
			EventMap[0x68] = AJG_EVENT_NEXT;
			EventMap[0x69] = AJG_EVENT_ORDER_JUMP;
			EventMap[0x6A] = AJG_EVENT_NOTE_LEN_ABS;
			EventMap[0x6B] = AJG_EVENT_DRUMS_ON;
			EventMap[0x6C] = AJG_EVENT_DRUMS_OFF;
			EventMap[0x6D] = AJG_EVENT_PAN_LR;
			EventMap[0x6E] = AJG_EVENT_PAN_R;
			EventMap[0x6F] = AJG_EVENT_PAN_L;
			EventMap[0x70] = AJG_EVENT_DUTY1;
			EventMap[0x71] = AJG_EVENT_DUTY2;
			EventMap[0x72] = AJG_EVENT_DUTY3;
			EventMap[0x73] = AJG_EVENT_HWENV;
			EventMap[0x74] = AJG_EVENT_AUTOPAN;
			EventMap[0x75] = AJG_EVENT_AUTODUTY;
			EventMap[0x76] = AJG_EVENT_FADE_ON;
			EventMap[0x77] = AJG_EVENT_FADE_OFF;
			EventMap[0x78] = AJG_EVENT_WAVEFORM;
			EventMap[0x79] = AJG_EVENT_BEND_ON;
			EventMap[0x7A] = AJG_EVENT_BEND_OFF;
			EventMap[0x7B] = AJG_EVENT_LOCAL_TRANSPOSE;
			EventMap[0x7C] = AJG_EVENT_RELEASE;
			EventMap[0x7D] = AJG_EVENT_ARP_OFF;
			EventMap[0x7E] = AJG_EVENT_PAT_GOTO;
			EventMap[0x7F] = AJG_EVENT_PAT_CALL;
			EventMap[0x80] = AJG_EVENT_CALL_CODE;
			EventMap[0x81] = AJG_EVENT_ENV_DIV;
			EventMap[0x82] = AJG_EVENT_NOTE_PAN;
			EventMap[0x83] = AJG_EVENT_ECHO_ON;
			EventMap[0x84] = AJG_EVENT_ECHO_OFF;
			for (j = 0x85; j <= 0x9D; j++)
			{
				EventMap[j] = AJG_EVENT_PROG_CHANGE;
			}
			for (j = 0x9E; j <= 0xAC; j++)
			{
				EventMap[j] = AJG_EVENT_ARP;
			}
			for (j = 0xAD; j <= 0xBC; j++)
			{
				EventMap[j] = AJG_EVENT_VOL;
			}
			for (j = 0xBD; j <= 0xCC; j++)
			{
				EventMap[j] = AJG_EVENT_VOLENV;
			}
			for (j = 0xCD; j <= 0xFF; j++)
			{
				EventMap[j] = AJG_EVENT_NOTE_LEN;
			}
			break;
		case AJG_VER_SMURF1:
			AJG_STATUS_NOTE_MIN = 0x00;
			AJG_STATUS_NOTE_MAX = 0x5F;
			AJG_STATUS_PROG_CHANGE_MIN = 0x84;
			AJG_STATUS_PROG_CHANGE_MAX = 0x8D;
			AJG_STATUS_ARP_MIN = 0x8E;
			AJG_STATUS_ARP_MAX = 0xA8;
			AJG_STATUS_VOLENV_MIN = 0xA9;
			AJG_STATUS_VOLENV_MAX = 0xB8;
			AJG_STATUS_NOTE_LEN_MIN = 0xB9;
			AJG_STATUS_NOTE_LEN_MAX = 0xE8;
			AJG_STATUS_REPEAT_START_MIN = 0xE9;
			AJG_STATUS_REPEAT_START_MAX = 0xFF;
			EventMap[0x60] = AJG_EVENT_GLIDE_ON;
			EventMap[0x61] = AJG_EVENT_GLIDE_OFF;
			EventMap[0x62] = AJG_EVENT_TIE2;
			EventMap[0x63] = AJG_EVENT_VIBRATO_ON;
			EventMap[0x64] = AJG_EVENT_VIBRATO_OFF;
			EventMap[0x65] = AJG_EVENT_TIE;
			EventMap[0x66] = AJG_EVENT_REST;
			EventMap[0x67] = AJG_EVENT_STOP_ALL;
			EventMap[0x68] = AJG_EVENT_STOP;
			EventMap[0x69] = AJG_EVENT_GLOBAL_TRANSPOSE;
			EventMap[0x6A] = AJG_EVENT_NEXT;
			EventMap[0x6B] = AJG_EVENT_NOTE_LEN_ABS;
			EventMap[0x6C] = AJG_EVENT_DRUMS_ON;
			EventMap[0x6D] = AJG_EVENT_DRUMS_OFF;
			EventMap[0x6E] = AJG_EVENT_PAN_LR;
			EventMap[0x6F] = AJG_EVENT_PAN_R;
			EventMap[0x70] = AJG_EVENT_PAN_L;
			EventMap[0x71] = AJG_EVENT_DUTY1;
			EventMap[0x72] = AJG_EVENT_DUTY2;
			EventMap[0x73] = AJG_EVENT_DUTY3;
			EventMap[0x74] = AJG_EVENT_HWENV;
			EventMap[0x75] = AJG_EVENT_AUTOPAN;
			EventMap[0x76] = AJG_EVENT_AUTODUTY;
			EventMap[0x77] = AJG_EVENT_FADE_ON;
			EventMap[0x78] = AJG_EVENT_FADE_OFF;
			EventMap[0x79] = AJG_EVENT_WAVEFORM;
			EventMap[0x7A] = AJG_EVENT_LOCAL_TRANSPOSE;
			EventMap[0x7B] = AJG_EVENT_RELEASE;
			EventMap[0x7C] = AJG_EVENT_ARP_OFF;
			EventMap[0x7D] = AJG_EVENT_PAT_GOTO;
			EventMap[0x7E] = AJG_EVENT_PAT_CALL;
			EventMap[0x7F] = AJG_EVENT_CALL_CODE;
			EventMap[0x80] = AJG_EVENT_REPEAT_END;
			EventMap[0x81] = AJG_EVENT_VOL_ABS;
			EventMap[0x82] = AJG_EVENT_SLIDE_UP;
			EventMap[0x83] = AJG_EVENT_SLIDE_DOWN;
			for (j = 0x84; j <= 0x8D; j++)
			{
				EventMap[j] = AJG_EVENT_PROG_CHANGE;
			}
			for (j = 0x8E; j <= 0xA8; j++)
			{
				EventMap[j] = AJG_EVENT_ARP;
			}
			for (j = 0xA9; j <= 0xB8; j++)
			{
				EventMap[j] = AJG_EVENT_VOLENV;
			}
			for (j = 0xB9; j <= 0xE8; j++)
			{
				EventMap[j] = AJG_EVENT_NOTE_LEN;
			}
			for (j = 0xE9; j <= 0xFF; j++)
			{
				EventMap[j] = AJG_EVENT_REPEAT_START;
			}
			break;
		case AJG_VER_OB:
			AJG_STATUS_NOTE_MIN = 0x00;
			AJG_STATUS_NOTE_MAX = 0x5F;
			AJG_STATUS_PROG_CHANGE_MIN = 0x84;
			AJG_STATUS_PROG_CHANGE_MAX = 0x90;
			AJG_STATUS_ARP_MIN = 0x91;
			AJG_STATUS_ARP_MAX = 0xAC;
			AJG_STATUS_VOLENV_MIN = 0xAD;
			AJG_STATUS_VOLENV_MAX = 0xBC;
			AJG_STATUS_NOTE_LEN_MIN = 0xBD;
			AJG_STATUS_NOTE_LEN_MAX = 0xEC;
			AJG_STATUS_REPEAT_START_MIN = 0xED;
			AJG_STATUS_REPEAT_START_MAX = 0xFF;
			EventMap[0x60] = AJG_EVENT_GLIDE_ON;
			EventMap[0x61] = AJG_EVENT_GLIDE_OFF;
			EventMap[0x62] = AJG_EVENT_TIE2;
			EventMap[0x63] = AJG_EVENT_VIBRATO_ON;
			EventMap[0x64] = AJG_EVENT_VIBRATO_OFF;
			EventMap[0x65] = AJG_EVENT_TIE;
			EventMap[0x66] = AJG_EVENT_REST;
			EventMap[0x67] = AJG_EVENT_STOP_ALL;
			EventMap[0x68] = AJG_EVENT_STOP;
			EventMap[0x69] = AJG_EVENT_GLOBAL_TRANSPOSE;
			EventMap[0x6A] = AJG_EVENT_NEXT;
			EventMap[0x6B] = AJG_EVENT_NOTE_LEN_ABS;
			EventMap[0x6C] = AJG_EVENT_DRUMS_ON;
			EventMap[0x6D] = AJG_EVENT_DRUMS_OFF;
			EventMap[0x6E] = AJG_EVENT_PAN_LR;
			EventMap[0x6F] = AJG_EVENT_PAN_R;
			EventMap[0x70] = AJG_EVENT_PAN_L;
			EventMap[0x71] = AJG_EVENT_DUTY1;
			EventMap[0x72] = AJG_EVENT_DUTY2;
			EventMap[0x73] = AJG_EVENT_DUTY3;
			EventMap[0x74] = AJG_EVENT_HWENV;
			EventMap[0x75] = AJG_EVENT_AUTOPAN;
			EventMap[0x76] = AJG_EVENT_AUTODUTY;
			EventMap[0x77] = AJG_EVENT_FADE_ON;
			EventMap[0x78] = AJG_EVENT_FADE_OFF;
			EventMap[0x79] = AJG_EVENT_WAVEFORM;
			EventMap[0x7A] = AJG_EVENT_LOCAL_TRANSPOSE;
			EventMap[0x7B] = AJG_EVENT_RELEASE;
			EventMap[0x7C] = AJG_EVENT_ARP_OFF;
			EventMap[0x7D] = AJG_EVENT_PAT_GOTO;
			EventMap[0x7E] = AJG_EVENT_PAT_CALL;
			EventMap[0x7F] = AJG_EVENT_CALL_CODE;
			EventMap[0x80] = AJG_EVENT_REPEAT_END;
			EventMap[0x81] = AJG_EVENT_VOL_ABS;
			EventMap[0x82] = AJG_EVENT_SLIDE_UP;
			EventMap[0x83] = AJG_EVENT_SLIDE_DOWN;
			for (j = 0x84; j <= 0x90; j++)
			{
				EventMap[j] = AJG_EVENT_PROG_CHANGE;
			}
			for (j = 0x91; j <= 0xAC; j++)
			{
				EventMap[j] = AJG_EVENT_ARP;
			}
			for (j = 0xAD; j <= 0xBC; j++)
			{
				EventMap[j] = AJG_EVENT_VOLENV;
			}
			for (j = 0xBD; j <= 0xEC; j++)
			{
				EventMap[j] = AJG_EVENT_NOTE_LEN;
			}
			for (j = 0xED; j <= 0xFF; j++)
			{
				EventMap[j] = AJG_EVENT_REPEAT_START;
			}
			break;
		case AJG_VER_OBC:
			AJG_STATUS_NOTE_MIN = 0x00;
			AJG_STATUS_NOTE_MAX = 0x5F;
			AJG_STATUS_PROG_CHANGE_MIN = 0x85;
			AJG_STATUS_PROG_CHANGE_MAX = 0x95;
			AJG_STATUS_ARP_MIN = 0x96;
			AJG_STATUS_ARP_MAX = 0xB1;
			AJG_STATUS_VOLENV_MIN = 0xB2;
			AJG_STATUS_VOLENV_MAX = 0xC1;
			AJG_STATUS_NOTE_LEN_MIN = 0xC2;
			AJG_STATUS_NOTE_LEN_MAX = 0xF1;
			AJG_STATUS_REPEAT_START_MIN = 0xF2;
			AJG_STATUS_REPEAT_START_MAX = 0xFF;
			EventMap[0x60] = AJG_EVENT_GLIDE_ON;
			EventMap[0x61] = AJG_EVENT_GLIDE_OFF;
			EventMap[0x62] = AJG_EVENT_TIE2;
			EventMap[0x63] = AJG_EVENT_VIBRATO_ON;
			EventMap[0x64] = AJG_EVENT_VIBRATO_OFF;
			EventMap[0x65] = AJG_EVENT_TIE;
			EventMap[0x66] = AJG_EVENT_REST;
			EventMap[0x67] = AJG_EVENT_STOP_ALL;
			EventMap[0x68] = AJG_EVENT_STOP;
			EventMap[0x69] = AJG_EVENT_GLOBAL_TRANSPOSE;
			EventMap[0x6A] = AJG_EVENT_NEXT;
			EventMap[0x6B] = AJG_EVENT_NOTE_LEN_ABS;
			EventMap[0x6C] = AJG_EVENT_DRUMS_ON;
			EventMap[0x6D] = AJG_EVENT_DRUMS_OFF;
			EventMap[0x6E] = AJG_EVENT_PAN_LR;
			EventMap[0x6F] = AJG_EVENT_PAN_R;
			EventMap[0x70] = AJG_EVENT_PAN_L;
			EventMap[0x71] = AJG_EVENT_DUTY1;
			EventMap[0x72] = AJG_EVENT_DUTY2;
			EventMap[0x73] = AJG_EVENT_DUTY3;
			EventMap[0x74] = AJG_EVENT_HWENV;
			EventMap[0x75] = AJG_EVENT_AUTOPAN;
			EventMap[0x76] = AJG_EVENT_AUTODUTY;
			EventMap[0x77] = AJG_EVENT_FADE_ON;
			EventMap[0x78] = AJG_EVENT_FADE_OFF;
			EventMap[0x79] = AJG_EVENT_WAVEFORM;
			EventMap[0x7A] = AJG_EVENT_LOCAL_TRANSPOSE;
			EventMap[0x7B] = AJG_EVENT_RELEASE;
			EventMap[0x7C] = AJG_EVENT_ARP_OFF;
			EventMap[0x7D] = AJG_EVENT_PAT_GOTO;
			EventMap[0x7E] = AJG_EVENT_PAT_CALL;
			EventMap[0x7F] = AJG_EVENT_CALL_CODE;
			EventMap[0x80] = AJG_EVENT_REPEAT_END;
			EventMap[0x81] = AJG_EVENT_VOL_ABS;
			EventMap[0x82] = AJG_EVENT_SLIDE_UP;
			EventMap[0x83] = AJG_EVENT_SLIDE_DOWN;
			EventMap[0x84] = AJG_EVENT_NOTE_HOOK;
			for (j = 0x85; j <= 0x95; j++)
			{
				EventMap[j] = AJG_EVENT_PROG_CHANGE;
			}
			for (j = 0x96; j <= 0xB1; j++)
			{
				EventMap[j] = AJG_EVENT_ARP;
			}
			for (j = 0xB2; j <= 0xC1; j++)
			{
				EventMap[j] = AJG_EVENT_VOLENV;
			}
			for (j = 0xC2; j <= 0xF1; j++)
			{
				EventMap[j] = AJG_EVENT_NOTE_LEN;
			}
			for (j = 0xF2; j <= 0xFF; j++)
			{
				EventMap[j] = AJG_EVENT_REPEAT_START;
			}
			break;
		case AJG_VER_SPIR:
			AJG_STATUS_NOTE_MIN = 0x00;
			AJG_STATUS_NOTE_MAX = 0x5F;
			AJG_STATUS_PROG_CHANGE_MIN = 0x85;
			AJG_STATUS_PROG_CHANGE_MAX = 0x91;
			AJG_STATUS_ARP_MIN = 0x92;
			AJG_STATUS_ARP_MAX = 0xAD;
			AJG_STATUS_VOLENV_MIN = 0xAE;
			AJG_STATUS_VOLENV_MAX = 0xBD;
			AJG_STATUS_NOTE_LEN_MIN = 0xBE;
			AJG_STATUS_NOTE_LEN_MAX = 0xED;
			AJG_STATUS_REPEAT_START_MIN = 0xEE;
			AJG_STATUS_REPEAT_START_MAX = 0xFF;
			EventMap[0x60] = AJG_EVENT_GLIDE_ON;
			EventMap[0x61] = AJG_EVENT_GLIDE_OFF;
			EventMap[0x62] = AJG_EVENT_TIE2;
			EventMap[0x63] = AJG_EVENT_VIBRATO_ON;
			EventMap[0x64] = AJG_EVENT_VIBRATO_OFF;
			EventMap[0x65] = AJG_EVENT_TIE;
			EventMap[0x66] = AJG_EVENT_REST;
			EventMap[0x67] = AJG_EVENT_STOP_ALL;
			EventMap[0x68] = AJG_EVENT_STOP;
			EventMap[0x69] = AJG_EVENT_GLOBAL_TRANSPOSE;
			EventMap[0x6A] = AJG_EVENT_NEXT;
			EventMap[0x6B] = AJG_EVENT_NOTE_LEN_ABS;
			EventMap[0x6C] = AJG_EVENT_DRUMS_ON;
			EventMap[0x6D] = AJG_EVENT_DRUMS_OFF;
			EventMap[0x6E] = AJG_EVENT_PAN_LR;
			EventMap[0x6F] = AJG_EVENT_PAN_R;
			EventMap[0x70] = AJG_EVENT_PAN_L;
			EventMap[0x71] = AJG_EVENT_DUTY1;
			EventMap[0x72] = AJG_EVENT_DUTY2;
			EventMap[0x73] = AJG_EVENT_DUTY3;
			EventMap[0x74] = AJG_EVENT_HWENV;
			EventMap[0x75] = AJG_EVENT_AUTOPAN;
			EventMap[0x76] = AJG_EVENT_AUTODUTY;
			EventMap[0x77] = AJG_EVENT_FADE_ON;
			EventMap[0x78] = AJG_EVENT_FADE_OFF;
			EventMap[0x79] = AJG_EVENT_WAVEFORM;
			EventMap[0x7A] = AJG_EVENT_LOCAL_TRANSPOSE;
			EventMap[0x7B] = AJG_EVENT_RELEASE;
			EventMap[0x7C] = AJG_EVENT_ARP_OFF;
			EventMap[0x7D] = AJG_EVENT_PAT_GOTO;
			EventMap[0x7E] = AJG_EVENT_PAT_CALL;
			EventMap[0x7F] = AJG_EVENT_CALL_CODE;
			EventMap[0x80] = AJG_EVENT_REPEAT_END;
			EventMap[0x81] = AJG_EVENT_VOL_ABS;
			EventMap[0x82] = AJG_EVENT_SLIDE_UP;
			EventMap[0x83] = AJG_EVENT_SLIDE_DOWN;
			EventMap[0x84] = AJG_EVENT_NOTE_HOOK;
			for (j = 0x85; j <= 0x91; j++)
			{
				EventMap[j] = AJG_EVENT_PROG_CHANGE;
			}
			for (j = 0x92; j <= 0xAD; j++)
			{
				EventMap[j] = AJG_EVENT_ARP;
			}
			for (j = 0xAE; j <= 0xBD; j++)
			{
				EventMap[j] = AJG_EVENT_VOLENV;
			}
			for (j = 0xBE; j <= 0xED; j++)
			{
				EventMap[j] = AJG_EVENT_NOTE_LEN;
			}
			for (j = 0xEE; j <= 0xFF; j++)
			{
				EventMap[j] = AJG_EVENT_REPEAT_START;
			}
			break;
		case AJG_VER_LL:
			AJG_STATUS_NOTE_MIN = 0x00;
			AJG_STATUS_NOTE_MAX = 0x5F;
			AJG_STATUS_PROG_CHANGE_MIN = 0x85;
			AJG_STATUS_PROG_CHANGE_MAX = 0x93;
			AJG_STATUS_ARP_MIN = 0x94;
			AJG_STATUS_ARP_MAX = 0xAF;
			AJG_STATUS_VOLENV_MIN = 0xB0;
			AJG_STATUS_VOLENV_MAX = 0xBF;
			AJG_STATUS_NOTE_LEN_MIN = 0xC0;
			AJG_STATUS_NOTE_LEN_MAX = 0xEF;
			AJG_STATUS_REPEAT_START_MIN = 0xF0;
			AJG_STATUS_REPEAT_START_MAX = 0xFF;
			EventMap[0x60] = AJG_EVENT_GLIDE_ON;
			EventMap[0x61] = AJG_EVENT_GLIDE_OFF;
			EventMap[0x62] = AJG_EVENT_TIE2;
			EventMap[0x63] = AJG_EVENT_VIBRATO_ON;
			EventMap[0x64] = AJG_EVENT_VIBRATO_OFF;
			EventMap[0x65] = AJG_EVENT_TIE;
			EventMap[0x66] = AJG_EVENT_REST;
			EventMap[0x67] = AJG_EVENT_STOP_ALL;
			EventMap[0x68] = AJG_EVENT_STOP;
			EventMap[0x69] = AJG_EVENT_GLOBAL_TRANSPOSE;
			EventMap[0x6A] = AJG_EVENT_NEXT;
			EventMap[0x6B] = AJG_EVENT_NOTE_LEN_ABS;
			EventMap[0x6C] = AJG_EVENT_DRUMS_ON;
			EventMap[0x6D] = AJG_EVENT_DRUMS_OFF;
			EventMap[0x6E] = AJG_EVENT_PAN_LR;
			EventMap[0x6F] = AJG_EVENT_PAN_R;
			EventMap[0x70] = AJG_EVENT_PAN_L;
			EventMap[0x71] = AJG_EVENT_DUTY1;
			EventMap[0x72] = AJG_EVENT_DUTY2;
			EventMap[0x73] = AJG_EVENT_DUTY3;
			EventMap[0x74] = AJG_EVENT_HWENV;
			EventMap[0x75] = AJG_EVENT_AUTOPAN;
			EventMap[0x76] = AJG_EVENT_AUTODUTY;
			EventMap[0x77] = AJG_EVENT_FADE_ON;
			EventMap[0x78] = AJG_EVENT_FADE_OFF;
			EventMap[0x79] = AJG_EVENT_WAVEFORM;
			EventMap[0x7A] = AJG_EVENT_LOCAL_TRANSPOSE;
			EventMap[0x7B] = AJG_EVENT_RELEASE;
			EventMap[0x7C] = AJG_EVENT_ARP_OFF;
			EventMap[0x7D] = AJG_EVENT_PAT_GOTO;
			EventMap[0x7E] = AJG_EVENT_PAT_CALL;
			EventMap[0x7F] = AJG_EVENT_CALL_CODE;
			EventMap[0x80] = AJG_EVENT_REPEAT_END;
			EventMap[0x81] = AJG_EVENT_VOL_ABS;
			EventMap[0x82] = AJG_EVENT_SLIDE_UP;
			EventMap[0x83] = AJG_EVENT_SLIDE_DOWN;
			EventMap[0x84] = AJG_EVENT_NOTE_HOOK;
			for (j = 0x85; j <= 0x93; j++)
			{
				EventMap[j] = AJG_EVENT_PROG_CHANGE;
			}
			for (j = 0x94; j <= 0xAF; j++)
			{
				EventMap[j] = AJG_EVENT_ARP;
			}
			for (j = 0xB0; j <= 0xBF; j++)
			{
				EventMap[j] = AJG_EVENT_VOLENV;
			}
			for (j = 0xC0; j <= 0xEF; j++)
			{
				EventMap[j] = AJG_EVENT_NOTE_LEN;
			}
			for (j = 0xF0; j <= 0xFF; j++)
			{
				EventMap[j] = AJG_EVENT_REPEAT_START;
			}
			break;
		case AJG_VER_MAUS:
			AJG_STATUS_NOTE_MIN = 0x00;
			AJG_STATUS_NOTE_MAX = 0x5F;
			AJG_STATUS_PROG_CHANGE_MIN = 0x85;
			AJG_STATUS_PROG_CHANGE_MAX = 0x92;
			AJG_STATUS_ARP_MIN = 0x93;
			AJG_STATUS_ARP_MAX = 0xAB;
			AJG_STATUS_VOLENV_MIN = 0xAC;
			AJG_STATUS_VOLENV_MAX = 0xBB;
			AJG_STATUS_NOTE_LEN_MIN = 0xBC;
			AJG_STATUS_NOTE_LEN_MAX = 0xEB;
			AJG_STATUS_REPEAT_START_MIN = 0xEC;
			AJG_STATUS_REPEAT_START_MAX = 0xFF;
			EventMap[0x60] = AJG_EVENT_GLIDE_ON;
			EventMap[0x61] = AJG_EVENT_GLIDE_OFF;
			EventMap[0x62] = AJG_EVENT_TIE2;
			EventMap[0x63] = AJG_EVENT_VIBRATO_ON;
			EventMap[0x64] = AJG_EVENT_VIBRATO_OFF;
			EventMap[0x65] = AJG_EVENT_TIE;
			EventMap[0x66] = AJG_EVENT_REST;
			EventMap[0x67] = AJG_EVENT_STOP_ALL;
			EventMap[0x68] = AJG_EVENT_STOP;
			EventMap[0x69] = AJG_EVENT_GLOBAL_TRANSPOSE;
			EventMap[0x6A] = AJG_EVENT_NEXT;
			EventMap[0x6B] = AJG_EVENT_NOTE_LEN_ABS;
			EventMap[0x6C] = AJG_EVENT_DRUMS_ON;
			EventMap[0x6D] = AJG_EVENT_DRUMS_OFF;
			EventMap[0x6E] = AJG_EVENT_PAN_LR;
			EventMap[0x6F] = AJG_EVENT_PAN_R;
			EventMap[0x70] = AJG_EVENT_PAN_L;
			EventMap[0x71] = AJG_EVENT_DUTY1;
			EventMap[0x72] = AJG_EVENT_DUTY2;
			EventMap[0x73] = AJG_EVENT_DUTY3;
			EventMap[0x74] = AJG_EVENT_HWENV;
			EventMap[0x75] = AJG_EVENT_AUTOPAN;
			EventMap[0x76] = AJG_EVENT_AUTODUTY;
			EventMap[0x77] = AJG_EVENT_FADE_ON;
			EventMap[0x78] = AJG_EVENT_FADE_OFF;
			EventMap[0x79] = AJG_EVENT_WAVEFORM;
			EventMap[0x7A] = AJG_EVENT_LOCAL_TRANSPOSE;
			EventMap[0x7B] = AJG_EVENT_RELEASE;
			EventMap[0x7C] = AJG_EVENT_ARP_OFF;
			EventMap[0x7D] = AJG_EVENT_PAT_GOTO;
			EventMap[0x7E] = AJG_EVENT_PAT_CALL;
			EventMap[0x7F] = AJG_EVENT_CALL_CODE;
			EventMap[0x80] = AJG_EVENT_REPEAT_END;
			EventMap[0x81] = AJG_EVENT_VOL_ABS;
			/*Die Maus line: NOTE_HOOK moves to $82; PORTA step, lead / PORTA_OFF replace SLIDE_UP/DOWN*/
			EventMap[0x82] = AJG_EVENT_NOTE_HOOK;
			EventMap[0x83] = AJG_EVENT_BEND_ON;
			EventMap[0x84] = AJG_EVENT_BEND_OFF;
			for (j = 0x85; j <= 0x92; j++)
			{
				EventMap[j] = AJG_EVENT_PROG_CHANGE;
			}
			for (j = 0x93; j <= 0xAB; j++)
			{
				EventMap[j] = AJG_EVENT_ARP;
			}
			for (j = 0xAC; j <= 0xBB; j++)
			{
				EventMap[j] = AJG_EVENT_VOLENV;
			}
			for (j = 0xBC; j <= 0xEB; j++)
			{
				EventMap[j] = AJG_EVENT_NOTE_LEN;
			}
			for (j = 0xEC; j <= 0xFF; j++)
			{
				EventMap[j] = AJG_EVENT_REPEAT_START;
			}
			break;
		case AJG_VER_TUROK1:
			AJG_STATUS_NOTE_MIN = 0x00;
			AJG_STATUS_NOTE_MAX = 0x5F;
			AJG_STATUS_PROG_CHANGE_MIN = 0x85;
			AJG_STATUS_PROG_CHANGE_MAX = 0x97;
			AJG_STATUS_ARP_MIN = 0x98;
			AJG_STATUS_ARP_MAX = 0xB3;
			AJG_STATUS_VOLENV_MIN = 0xB4;
			AJG_STATUS_VOLENV_MAX = 0xC3;
			AJG_STATUS_NOTE_LEN_MIN = 0xC4;
			AJG_STATUS_NOTE_LEN_MAX = 0xF3;
			AJG_STATUS_REPEAT_START_MIN = 0xF4;
			AJG_STATUS_REPEAT_START_MAX = 0xFF;
			EventMap[0x60] = AJG_EVENT_GLIDE_ON;
			EventMap[0x61] = AJG_EVENT_GLIDE_OFF;
			EventMap[0x62] = AJG_EVENT_TIE2;
			EventMap[0x63] = AJG_EVENT_VIBRATO_ON;
			EventMap[0x64] = AJG_EVENT_VIBRATO_OFF;
			EventMap[0x65] = AJG_EVENT_TIE;
			EventMap[0x66] = AJG_EVENT_REST;
			EventMap[0x67] = AJG_EVENT_STOP_ALL;
			EventMap[0x68] = AJG_EVENT_STOP;
			EventMap[0x69] = AJG_EVENT_GLOBAL_TRANSPOSE;
			EventMap[0x6A] = AJG_EVENT_NEXT;
			EventMap[0x6B] = AJG_EVENT_NOTE_LEN_ABS;
			EventMap[0x6C] = AJG_EVENT_DRUMS_ON;
			EventMap[0x6D] = AJG_EVENT_DRUMS_OFF;
			EventMap[0x6E] = AJG_EVENT_PAN_LR;
			EventMap[0x6F] = AJG_EVENT_PAN_R;
			EventMap[0x70] = AJG_EVENT_PAN_L;
			EventMap[0x71] = AJG_EVENT_DUTY1;
			EventMap[0x72] = AJG_EVENT_DUTY2;
			EventMap[0x73] = AJG_EVENT_DUTY3;
			EventMap[0x74] = AJG_EVENT_HWENV;
			EventMap[0x75] = AJG_EVENT_AUTOPAN;
			EventMap[0x76] = AJG_EVENT_AUTODUTY;
			EventMap[0x77] = AJG_EVENT_FADE_ON;
			EventMap[0x78] = AJG_EVENT_FADE_OFF;
			EventMap[0x79] = AJG_EVENT_WAVEFORM;
			EventMap[0x7A] = AJG_EVENT_LOCAL_TRANSPOSE;
			EventMap[0x7B] = AJG_EVENT_RELEASE;
			EventMap[0x7C] = AJG_EVENT_ARP_OFF;
			EventMap[0x7D] = AJG_EVENT_PAT_GOTO;
			EventMap[0x7E] = AJG_EVENT_PAT_CALL;
			EventMap[0x7F] = AJG_EVENT_CALL_CODE;
			EventMap[0x80] = AJG_EVENT_REPEAT_END;
			EventMap[0x81] = AJG_EVENT_VOL_ABS;
			EventMap[0x82] = AJG_EVENT_SLIDE_UP;
			EventMap[0x83] = AJG_EVENT_SLIDE_DOWN;
			EventMap[0x84] = AJG_EVENT_NOTE_HOOK;
			for (j = 0x85; j <= 0x97; j++)
			{
				EventMap[j] = AJG_EVENT_PROG_CHANGE;
			}
			for (j = 0x98; j <= 0xB3; j++)
			{
				EventMap[j] = AJG_EVENT_ARP;
			}
			for (j = 0xB4; j <= 0xC3; j++)
			{
				EventMap[j] = AJG_EVENT_VOLENV;
			}
			for (j = 0xC4; j <= 0xF3; j++)
			{
				EventMap[j] = AJG_EVENT_NOTE_LEN;
			}
			for (j = 0xF4; j <= 0xFF; j++)
			{
				EventMap[j] = AJG_EVENT_REPEAT_START;
			}
			break;
		case AJG_VER_TUROK2:
			AJG_STATUS_NOTE_MIN = 0x00;
			AJG_STATUS_NOTE_MAX = 0x5F;
			AJG_STATUS_PROG_CHANGE_MIN = 0x85;
			AJG_STATUS_PROG_CHANGE_MAX = 0x9A;
			AJG_STATUS_ARP_MIN = 0x9B;
			AJG_STATUS_ARP_MAX = 0xB6;
			AJG_STATUS_VOLENV_MIN = 0xB7;
			AJG_STATUS_VOLENV_MAX = 0xC6;
			AJG_STATUS_NOTE_LEN_MIN = 0xC7;
			AJG_STATUS_NOTE_LEN_MAX = 0xF6;
			AJG_STATUS_REPEAT_START_MIN = 0xF7;
			AJG_STATUS_REPEAT_START_MAX = 0xFF;
			EventMap[0x60] = AJG_EVENT_GLIDE_ON;
			EventMap[0x61] = AJG_EVENT_GLIDE_OFF;
			EventMap[0x62] = AJG_EVENT_TIE2;
			EventMap[0x63] = AJG_EVENT_VIBRATO_ON;
			EventMap[0x64] = AJG_EVENT_VIBRATO_OFF;
			EventMap[0x65] = AJG_EVENT_TIE;
			EventMap[0x66] = AJG_EVENT_REST;
			EventMap[0x67] = AJG_EVENT_STOP_ALL;
			EventMap[0x68] = AJG_EVENT_STOP;
			EventMap[0x69] = AJG_EVENT_GLOBAL_TRANSPOSE;
			EventMap[0x6A] = AJG_EVENT_NEXT;
			EventMap[0x6B] = AJG_EVENT_NOTE_LEN_ABS;
			EventMap[0x6C] = AJG_EVENT_DRUMS_ON;
			EventMap[0x6D] = AJG_EVENT_DRUMS_OFF;
			EventMap[0x6E] = AJG_EVENT_PAN_LR;
			EventMap[0x6F] = AJG_EVENT_PAN_R;
			EventMap[0x70] = AJG_EVENT_PAN_L;
			EventMap[0x71] = AJG_EVENT_DUTY1;
			EventMap[0x72] = AJG_EVENT_DUTY2;
			EventMap[0x73] = AJG_EVENT_DUTY3;
			EventMap[0x74] = AJG_EVENT_HWENV;
			EventMap[0x75] = AJG_EVENT_AUTOPAN;
			EventMap[0x76] = AJG_EVENT_AUTODUTY;
			EventMap[0x77] = AJG_EVENT_FADE_ON;
			EventMap[0x78] = AJG_EVENT_FADE_OFF;
			EventMap[0x79] = AJG_EVENT_WAVEFORM;
			EventMap[0x7A] = AJG_EVENT_LOCAL_TRANSPOSE;
			EventMap[0x7B] = AJG_EVENT_RELEASE;
			EventMap[0x7C] = AJG_EVENT_ARP_OFF;
			EventMap[0x7D] = AJG_EVENT_PAT_GOTO;
			EventMap[0x7E] = AJG_EVENT_PAT_CALL;
			EventMap[0x7F] = AJG_EVENT_CALL_CODE;
			EventMap[0x80] = AJG_EVENT_REPEAT_END;
			EventMap[0x81] = AJG_EVENT_VOL_ABS;
			EventMap[0x82] = AJG_EVENT_SLIDE_UP;
			EventMap[0x83] = AJG_EVENT_SLIDE_DOWN;
			EventMap[0x84] = AJG_EVENT_NOTE_HOOK;
			for (j = 0x85; j <= 0x9A; j++)
			{
				EventMap[j] = AJG_EVENT_PROG_CHANGE;
			}
			for (j = 0x9B; j <= 0xB6; j++)
			{
				EventMap[j] = AJG_EVENT_ARP;
			}
			for (j = 0xB7; j <= 0xC6; j++)
			{
				EventMap[j] = AJG_EVENT_VOLENV;
			}
			for (j = 0xC7; j <= 0xF6; j++)
			{
				EventMap[j] = AJG_EVENT_NOTE_LEN;
			}
			for (j = 0xF7; j <= 0xFF; j++)
			{
				EventMap[j] = AJG_EVENT_REPEAT_START;
			}
			break;
		case AJG_VER_SYL:
			AJG_STATUS_NOTE_MIN = 0x00;
			AJG_STATUS_NOTE_MAX = 0x5F;
			AJG_STATUS_PROG_CHANGE_MIN = 0x85;
			AJG_STATUS_PROG_CHANGE_MAX = 0x93;
			AJG_STATUS_ARP_MIN = 0x94;
			AJG_STATUS_ARP_MAX = 0xAC;
			AJG_STATUS_VOLENV_MIN = 0xAD;
			AJG_STATUS_VOLENV_MAX = 0xBC;
			AJG_STATUS_NOTE_LEN_MIN = 0xBD;
			AJG_STATUS_NOTE_LEN_MAX = 0xEC;
			AJG_STATUS_REPEAT_START_MIN = 0xED;
			AJG_STATUS_REPEAT_START_MAX = 0xFF;
			EventMap[0x60] = AJG_EVENT_GLIDE_ON;
			EventMap[0x61] = AJG_EVENT_GLIDE_OFF;
			EventMap[0x62] = AJG_EVENT_TIE2;
			EventMap[0x63] = AJG_EVENT_VIBRATO_ON;
			EventMap[0x64] = AJG_EVENT_VIBRATO_OFF;
			EventMap[0x65] = AJG_EVENT_TIE;
			EventMap[0x66] = AJG_EVENT_REST;
			EventMap[0x67] = AJG_EVENT_STOP_ALL;
			EventMap[0x68] = AJG_EVENT_STOP;
			EventMap[0x69] = AJG_EVENT_GLOBAL_TRANSPOSE;
			EventMap[0x6A] = AJG_EVENT_NEXT;
			EventMap[0x6B] = AJG_EVENT_NOTE_LEN_ABS;
			EventMap[0x6C] = AJG_EVENT_DRUMS_ON;
			EventMap[0x6D] = AJG_EVENT_DRUMS_OFF;
			EventMap[0x6E] = AJG_EVENT_PAN_LR;
			EventMap[0x6F] = AJG_EVENT_PAN_R;
			EventMap[0x70] = AJG_EVENT_PAN_L;
			EventMap[0x71] = AJG_EVENT_DUTY1;
			EventMap[0x72] = AJG_EVENT_DUTY2;
			EventMap[0x73] = AJG_EVENT_DUTY3;
			EventMap[0x74] = AJG_EVENT_HWENV;
			EventMap[0x75] = AJG_EVENT_AUTOPAN;
			EventMap[0x76] = AJG_EVENT_AUTODUTY;
			EventMap[0x77] = AJG_EVENT_FADE_ON;
			EventMap[0x78] = AJG_EVENT_FADE_OFF;
			EventMap[0x79] = AJG_EVENT_WAVEFORM;
			EventMap[0x7A] = AJG_EVENT_LOCAL_TRANSPOSE;
			EventMap[0x7B] = AJG_EVENT_RELEASE;
			EventMap[0x7C] = AJG_EVENT_ARP_OFF;
			EventMap[0x7D] = AJG_EVENT_PAT_GOTO;
			EventMap[0x7E] = AJG_EVENT_PAT_CALL;
			EventMap[0x7F] = AJG_EVENT_CALL_CODE;
			EventMap[0x80] = AJG_EVENT_REPEAT_END;
			EventMap[0x81] = AJG_EVENT_VOL_ABS;
			/*Die Maus line: NOTE_HOOK moves to $82; PORTA step, lead / PORTA_OFF replace SLIDE_UP/DOWN*/
			EventMap[0x82] = AJG_EVENT_NOTE_HOOK;
			EventMap[0x83] = AJG_EVENT_BEND_ON;
			EventMap[0x84] = AJG_EVENT_BEND_OFF;
			for (j = 0x85; j <= 0x93; j++)
			{
				EventMap[j] = AJG_EVENT_PROG_CHANGE;
			}
			for (j = 0x94; j <= 0xAC; j++)
			{
				EventMap[j] = AJG_EVENT_ARP;
			}
			for (j = 0xAD; j <= 0xBC; j++)
			{
				EventMap[j] = AJG_EVENT_VOLENV;
			}
			for (j = 0xBD; j <= 0xEC; j++)
			{
				EventMap[j] = AJG_EVENT_NOTE_LEN;
			}
			for (j = 0xED; j <= 0xFF; j++)
			{
				EventMap[j] = AJG_EVENT_REPEAT_START;
			}
			break;
		case AJG_VER_RON:
			AJG_STATUS_NOTE_MIN = 0x00;
			AJG_STATUS_NOTE_MAX = 0x5F;
			AJG_STATUS_PROG_CHANGE_MIN = 0x89;
			AJG_STATUS_PROG_CHANGE_MAX = 0x9B;
			AJG_STATUS_ARP_MIN = 0x9C;
			AJG_STATUS_ARP_MAX = 0xB7;
			AJG_STATUS_VOLENV_MIN = 0xB8;
			AJG_STATUS_VOLENV_MAX = 0xC7;
			AJG_STATUS_NOTE_LEN_MIN = 0xC8;
			AJG_STATUS_NOTE_LEN_MAX = 0xF7;
			AJG_STATUS_REPEAT_START_MIN = 0xF8;
			AJG_STATUS_REPEAT_START_MAX = 0xFF;
			EventMap[0x60] = AJG_EVENT_GLIDE_ON;
			EventMap[0x61] = AJG_EVENT_GLIDE_OFF;
			EventMap[0x62] = AJG_EVENT_TIE2;
			EventMap[0x63] = AJG_EVENT_VIBRATO_ON;
			EventMap[0x64] = AJG_EVENT_VIBRATO_OFF;
			EventMap[0x65] = AJG_EVENT_TIE;
			EventMap[0x66] = AJG_EVENT_REST;
			EventMap[0x67] = AJG_EVENT_STOP_ALL;
			EventMap[0x68] = AJG_EVENT_STOP;
			EventMap[0x69] = AJG_EVENT_GLOBAL_TRANSPOSE;
			EventMap[0x6A] = AJG_EVENT_NEXT;
			EventMap[0x6B] = AJG_EVENT_NOTE_LEN_ABS;
			EventMap[0x6C] = AJG_EVENT_DRUMS_ON;
			EventMap[0x6D] = AJG_EVENT_DRUMS_OFF;
			EventMap[0x6E] = AJG_EVENT_PAN_LR;
			EventMap[0x6F] = AJG_EVENT_PAN_R;
			EventMap[0x70] = AJG_EVENT_PAN_L;
			EventMap[0x71] = AJG_EVENT_DUTY1;
			EventMap[0x72] = AJG_EVENT_DUTY2;
			EventMap[0x73] = AJG_EVENT_DUTY3;
			EventMap[0x74] = AJG_EVENT_HWENV;
			EventMap[0x75] = AJG_EVENT_AUTOPAN;
			EventMap[0x76] = AJG_EVENT_AUTODUTY;
			EventMap[0x77] = AJG_EVENT_FADE_ON;
			EventMap[0x78] = AJG_EVENT_FADE_OFF;
			EventMap[0x79] = AJG_EVENT_WAVEFORM;
			EventMap[0x7A] = AJG_EVENT_LOCAL_TRANSPOSE;
			EventMap[0x7B] = AJG_EVENT_RELEASE;
			EventMap[0x7C] = AJG_EVENT_ARP_OFF;
			EventMap[0x7D] = AJG_EVENT_PAT_GOTO;
			EventMap[0x7E] = AJG_EVENT_PAT_CALL;
			EventMap[0x7F] = AJG_EVENT_CALL_CODE;
			EventMap[0x80] = AJG_EVENT_REPEAT_END;
			EventMap[0x81] = AJG_EVENT_VOL_ABS;
			EventMap[0x82] = AJG_EVENT_SLIDE_UP;
			EventMap[0x83] = AJG_EVENT_SLIDE_DOWN;
			EventMap[0x84] = AJG_EVENT_NOTE_HOOK;
			EventMap[0x85] = AJG_EVENT_GLISS1;
			EventMap[0x86] = AJG_EVENT_GLISS2;
			EventMap[0x87] = AJG_EVENT_GLISS3;
			EventMap[0x88] = AJG_EVENT_GLISS_OFF;
			for (j = 0x89; j <= 0x9B; j++)
			{
				EventMap[j] = AJG_EVENT_PROG_CHANGE;
			}
			for (j = 0x9C; j <= 0xB7; j++)
			{
				EventMap[j] = AJG_EVENT_ARP;
			}
			for (j = 0xB8; j <= 0xC7; j++)
			{
				EventMap[j] = AJG_EVENT_VOLENV;
			}
			for (j = 0xC8; j <= 0xF7; j++)
			{
				EventMap[j] = AJG_EVENT_NOTE_LEN;
			}
			for (j = 0xF8; j <= 0xFF; j++)
			{
				EventMap[j] = AJG_EVENT_REPEAT_START;
			}
			break;
		case AJG_VER_TUROKR:
			AJG_STATUS_NOTE_MIN = 0x00;
			AJG_STATUS_NOTE_MAX = 0x5F;
			AJG_STATUS_PROG_CHANGE_MIN = 0x8B;
			AJG_STATUS_PROG_CHANGE_MAX = 0x9F;
			AJG_STATUS_ARP_MIN = 0xA0;
			AJG_STATUS_ARP_MAX = 0xB7;
			AJG_STATUS_VOLENV_MIN = 0xB8;
			AJG_STATUS_VOLENV_MAX = 0xC7;
			AJG_STATUS_NOTE_LEN_MIN = 0xC8;
			AJG_STATUS_NOTE_LEN_MAX = 0xF7;
			AJG_STATUS_REPEAT_START_MIN = 0xF8;
			AJG_STATUS_REPEAT_START_MAX = 0xFF;
			EventMap[0x60] = AJG_EVENT_GLIDE_ON;
			EventMap[0x61] = AJG_EVENT_GLIDE_OFF;
			EventMap[0x62] = AJG_EVENT_TIE2;
			EventMap[0x63] = AJG_EVENT_VIBRATO_ON;
			EventMap[0x64] = AJG_EVENT_VIBRATO_OFF;
			EventMap[0x65] = AJG_EVENT_TIE;
			EventMap[0x66] = AJG_EVENT_REST;
			EventMap[0x67] = AJG_EVENT_STOP_ALL;
			EventMap[0x68] = AJG_EVENT_STOP;
			EventMap[0x69] = AJG_EVENT_GLOBAL_TRANSPOSE;
			EventMap[0x6A] = AJG_EVENT_NEXT;
			EventMap[0x6B] = AJG_EVENT_NOTE_LEN_ABS;
			EventMap[0x6C] = AJG_EVENT_DRUMS_ON;
			EventMap[0x6D] = AJG_EVENT_DRUMS_OFF;
			EventMap[0x6E] = AJG_EVENT_PAN_LR;
			EventMap[0x6F] = AJG_EVENT_PAN_R;
			EventMap[0x70] = AJG_EVENT_PAN_L;
			EventMap[0x71] = AJG_EVENT_DUTY1;
			EventMap[0x72] = AJG_EVENT_DUTY2;
			EventMap[0x73] = AJG_EVENT_DUTY3;
			EventMap[0x74] = AJG_EVENT_DUTY4;
			EventMap[0x75] = AJG_EVENT_HWENV;
			EventMap[0x76] = AJG_EVENT_AUTOPAN;
			EventMap[0x77] = AJG_EVENT_AUTODUTY;
			EventMap[0x78] = AJG_EVENT_FADE_ON;
			EventMap[0x79] = AJG_EVENT_FADE_OFF;
			EventMap[0x7A] = AJG_EVENT_WAVEFORM;
			EventMap[0x7B] = AJG_EVENT_LOCAL_TRANSPOSE;
			EventMap[0x7C] = AJG_EVENT_RELEASE;
			EventMap[0x7D] = AJG_EVENT_ARP_OFF;
			EventMap[0x7E] = AJG_EVENT_PAT_GOTO;
			EventMap[0x7F] = AJG_EVENT_PAT_CALL;
			EventMap[0x80] = AJG_EVENT_CALL_CODE;
			EventMap[0x81] = AJG_EVENT_REPEAT_END;
			EventMap[0x82] = AJG_EVENT_VOL_ABS;
			EventMap[0x83] = AJG_EVENT_SLIDE_UP;
			EventMap[0x84] = AJG_EVENT_SLIDE_DOWN;
			EventMap[0x85] = AJG_EVENT_PINGPONG_ON;
			EventMap[0x86] = AJG_EVENT_PINGPONG_OFF;
			EventMap[0x87] = AJG_EVENT_GLISS1;
			EventMap[0x88] = AJG_EVENT_GLISS2;
			EventMap[0x89] = AJG_EVENT_GLISS3;
			EventMap[0x8A] = AJG_EVENT_GLISS_OFF;
			for (j = 0x8B; j <= 0x9F; j++)
			{
				EventMap[j] = AJG_EVENT_PROG_CHANGE;
			}
			for (j = 0xA0; j <= 0xB7; j++)
			{
				EventMap[j] = AJG_EVENT_ARP;
			}
			for (j = 0xB8; j <= 0xC7; j++)
			{
				EventMap[j] = AJG_EVENT_VOLENV;
			}
			for (j = 0xC8; j <= 0xF7; j++)
			{
				EventMap[j] = AJG_EVENT_NOTE_LEN;
			}
			for (j = 0xF8; j <= 0xFF; j++)
			{
				EventMap[j] = AJG_EVENT_REPEAT_START;
			}
			break;
		case AJG_VER_RB:
			AJG_STATUS_NOTE_MIN = 0x00;
			AJG_STATUS_NOTE_MAX = 0x5F;
			AJG_STATUS_PROG_CHANGE_MIN = 0x8C;
			AJG_STATUS_PROG_CHANGE_MAX = 0xA0;
			AJG_STATUS_ARP_MIN = 0xA1;
			AJG_STATUS_ARP_MAX = 0xB7;
			AJG_STATUS_VOLENV_MIN = 0xB8;
			AJG_STATUS_VOLENV_MAX = 0xC7;
			AJG_STATUS_NOTE_LEN_MIN = 0xC8;
			AJG_STATUS_NOTE_LEN_MAX = 0xF7;
			AJG_STATUS_REPEAT_START_MIN = 0xF8;
			AJG_STATUS_REPEAT_START_MAX = 0xFF;
			EventMap[0x60] = AJG_EVENT_GLIDE_ON;
			EventMap[0x61] = AJG_EVENT_GLIDE_OFF;
			EventMap[0x62] = AJG_EVENT_TIE2;
			EventMap[0x63] = AJG_EVENT_VIBRATO_ON;
			EventMap[0x64] = AJG_EVENT_VIBRATO_OFF;
			EventMap[0x65] = AJG_EVENT_TIE;
			EventMap[0x66] = AJG_EVENT_REST;
			EventMap[0x67] = AJG_EVENT_STOP_ALL;
			EventMap[0x68] = AJG_EVENT_STOP;
			EventMap[0x69] = AJG_EVENT_GLOBAL_TRANSPOSE;
			EventMap[0x6A] = AJG_EVENT_NEXT;
			EventMap[0x6B] = AJG_EVENT_NOTE_LEN_ABS;
			EventMap[0x6C] = AJG_EVENT_DRUMS_ON;
			EventMap[0x6D] = AJG_EVENT_DRUMS_OFF;
			EventMap[0x6E] = AJG_EVENT_PAN_LR;
			EventMap[0x6F] = AJG_EVENT_PAN_R;
			EventMap[0x70] = AJG_EVENT_PAN_L;
			EventMap[0x71] = AJG_EVENT_DUTY1;
			EventMap[0x72] = AJG_EVENT_DUTY2;
			EventMap[0x73] = AJG_EVENT_DUTY3;
			EventMap[0x74] = AJG_EVENT_DUTY4;
			EventMap[0x75] = AJG_EVENT_HWENV;
			EventMap[0x76] = AJG_EVENT_AUTOPAN;
			EventMap[0x77] = AJG_EVENT_AUTODUTY;
			EventMap[0x78] = AJG_EVENT_FADE_ON;
			EventMap[0x79] = AJG_EVENT_FADE_OFF;
			EventMap[0x7A] = AJG_EVENT_WAVEFORM;
			EventMap[0x7B] = AJG_EVENT_LOCAL_TRANSPOSE;
			EventMap[0x7C] = AJG_EVENT_RELEASE;
			EventMap[0x7D] = AJG_EVENT_ARP_OFF;
			EventMap[0x7E] = AJG_EVENT_PAT_GOTO;
			EventMap[0x7F] = AJG_EVENT_PAT_CALL;
			EventMap[0x80] = AJG_EVENT_CALL_CODE;
			EventMap[0x81] = AJG_EVENT_REPEAT_END;
			EventMap[0x82] = AJG_EVENT_VOL_ABS;
			EventMap[0x83] = AJG_EVENT_SLIDE_UP;
			EventMap[0x84] = AJG_EVENT_SLIDE_DOWN;
			EventMap[0x85] = AJG_EVENT_PINGPONG_ON;
			EventMap[0x86] = AJG_EVENT_PINGPONG_OFF;
			EventMap[0x87] = AJG_EVENT_GLISS1;
			EventMap[0x88] = AJG_EVENT_GLISS2;
			EventMap[0x89] = AJG_EVENT_GLISS3;
			EventMap[0x8A] = AJG_EVENT_GLISS_OFF;
			EventMap[0x8B] = AJG_EVENT_NOP;
			for (j = 0x8C; j <= 0xA0; j++)
			{
				EventMap[j] = AJG_EVENT_PROG_CHANGE;
			}
			for (j = 0xA1; j <= 0xB7; j++)
			{
				EventMap[j] = AJG_EVENT_ARP;
			}
			for (j = 0xB8; j <= 0xC7; j++)
			{
				EventMap[j] = AJG_EVENT_VOLENV;
			}
			for (j = 0xC8; j <= 0xF7; j++)
			{
				EventMap[j] = AJG_EVENT_NOTE_LEN;
			}
			for (j = 0xF8; j <= 0xFF; j++)
			{
				EventMap[j] = AJG_EVENT_REPEAT_START;
			}
			break;
		case AJG_VER_BF:
			AJG_STATUS_NOTE_MIN = 0x00;
			AJG_STATUS_NOTE_MAX = 0x5F;
			AJG_STATUS_PROG_CHANGE_MIN = 0x8A;
			AJG_STATUS_PROG_CHANGE_MAX = 0x9E;
			AJG_STATUS_ARP_MIN = 0x9F;
			AJG_STATUS_ARP_MAX = 0xAE;
			AJG_STATUS_VOLENV_MIN = 0xAF;
			AJG_STATUS_VOLENV_MAX = 0xBE;
			AJG_STATUS_NOTE_LEN_MIN = 0xBF;
			AJG_STATUS_NOTE_LEN_MAX = 0xEE;
			AJG_STATUS_REPEAT_START_MIN = 0xEF;
			AJG_STATUS_REPEAT_START_MAX = 0xFF;
			EventMap[0x60] = AJG_EVENT_GLIDE_ON;
			EventMap[0x61] = AJG_EVENT_GLIDE_OFF;
			EventMap[0x62] = AJG_EVENT_TIE2;
			EventMap[0x63] = AJG_EVENT_VIBRATO_ON;
			EventMap[0x64] = AJG_EVENT_VIBRATO_OFF;
			EventMap[0x65] = AJG_EVENT_TIE;
			EventMap[0x66] = AJG_EVENT_REST;
			EventMap[0x67] = AJG_EVENT_STOP_ALL;
			EventMap[0x68] = AJG_EVENT_STOP;
			EventMap[0x69] = AJG_EVENT_GLOBAL_TRANSPOSE;
			EventMap[0x6A] = AJG_EVENT_NEXT;
			EventMap[0x6B] = AJG_EVENT_NOTE_LEN_ABS;
			EventMap[0x6C] = AJG_EVENT_DRUMS_ON;
			EventMap[0x6D] = AJG_EVENT_DRUMS_OFF;
			EventMap[0x6E] = AJG_EVENT_PAN_LR;
			EventMap[0x6F] = AJG_EVENT_PAN_R;
			EventMap[0x70] = AJG_EVENT_PAN_L;
			EventMap[0x71] = AJG_EVENT_DUTY1;
			EventMap[0x72] = AJG_EVENT_DUTY2;
			EventMap[0x73] = AJG_EVENT_DUTY3;
			EventMap[0x74] = AJG_EVENT_DUTY4;
			EventMap[0x75] = AJG_EVENT_HWENV;
			EventMap[0x76] = AJG_EVENT_AUTOPAN;
			EventMap[0x77] = AJG_EVENT_AUTODUTY;
			EventMap[0x78] = AJG_EVENT_FADE_ON;
			EventMap[0x79] = AJG_EVENT_FADE_OFF;
			EventMap[0x7A] = AJG_EVENT_WAVEFORM;
			EventMap[0x7B] = AJG_EVENT_LOCAL_TRANSPOSE;
			EventMap[0x7C] = AJG_EVENT_RELEASE;
			EventMap[0x7D] = AJG_EVENT_ARP_OFF;
			EventMap[0x7E] = AJG_EVENT_PAT_GOTO;
			EventMap[0x7F] = AJG_EVENT_PAT_CALL;
			EventMap[0x80] = AJG_EVENT_CALL_CODE;
			EventMap[0x81] = AJG_EVENT_REPEAT_END;
			EventMap[0x82] = AJG_EVENT_VOL_ABS;
			EventMap[0x83] = AJG_EVENT_PINGPONG_ON;
			EventMap[0x84] = AJG_EVENT_PINGPONG_OFF;
			EventMap[0x85] = AJG_EVENT_GLISS1;
			EventMap[0x86] = AJG_EVENT_GLISS2;
			EventMap[0x87] = AJG_EVENT_GLISS3;
			EventMap[0x88] = AJG_EVENT_GLISS_OFF;
			EventMap[0x89] = AJG_EVENT_ARP_INLINE;
			for (j = 0x8A; j <= 0x9E; j++)
			{
				EventMap[j] = AJG_EVENT_PROG_CHANGE;
			}
			for (j = 0x9F; j <= 0xAE; j++)
			{
				EventMap[j] = AJG_EVENT_ARP;
			}
			for (j = 0xAF; j <= 0xBE; j++)
			{
				EventMap[j] = AJG_EVENT_VOLENV;
			}
			for (j = 0xBF; j <= 0xEE; j++)
			{
				EventMap[j] = AJG_EVENT_NOTE_LEN;
			}
			for (j = 0xEF; j <= 0xFF; j++)
			{
				EventMap[j] = AJG_EVENT_REPEAT_START;
			}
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
			/*Write MIDI chunk header with "MTrk"*/
			WriteBE32(&multiMidData[curTrack][midPosM[curTrack]], 0x4D54726B);
			midPosM[curTrack] += 8;
			midTrackBase = midPosM[curTrack];

			curNotes[curTrack] = 0;
			curNoteLens[curTrack] = 0;
			curInsts[curTrack] = 0;
			tracksEnd[curTrack] = 0;
			inMacros[curTrack] = 0;
			transposes[curTrack] = 0;
			startVols[curTrack] = 15;
			atkBytes[curTrack] = 0;
			hwModes[curTrack] = 0;
			/*Version 4 pulse channels play HWENV only; start at full volume until one is set*/
			hwEnvs[curTrack] = AJGIsV4() ? 0xF0 : 0;
			hookOn[curTrack] = 0;
			hookPrev[curTrack] = 0;
			hookCur[curTrack] = 0;
			repeats[curTrack][0] = 0;
			repeats[curTrack][1] = 0;
			attens[curTrack] = 0;
			inInstrs[curTrack] = 0;
			instrRets[curTrack] = 0;
			echoRd[curTrack] = 0;
			echoWr[curTrack] = 0;
			echoNote[curTrack] = 0;
			for (k = 0; k < 9; k++)
			{
				echoBuf[curTrack][k] = 0;
			}
			pitchBend[curTrack] = 0;

			/*Add track header*/
			valSize = AJGWriteDeltaTime(multiMidData[curTrack], midPosM[curTrack], 0);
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
		transpose = 0;

		/*Noise track and drum sequencer state*/
		drumMidPos = midPosM[3];
		drumLastTime = 0;
		drumPending = 0;
		drumFirstNote = 1;
		drumSeqOn = 0;
		drumSeqPos = 0;
		drumSeqTempo = 1;
		drumSeqNext = 0;
		drumSeqPat = 0;
		drumLevel = 15;

		/*Find the order lists and the instrument table in the song routine*/
		if (AJGParseSongRoutine(ptr) < 3)
		{
			printf("  Note: %i channel(s) started by the song routine at 0x%04X\n", foundChans, ptr);
		}

		if (drvVers == AJG_VER_POPUP || drvVers == AJG_VER_POPUPU)
		{
			/*Version 1: one fixed table, found from the INSTR handler:
			sub (first INSTR byte - 1) / add a / ld hl, table*/
			instrBase = 0;
			for (k = bankSize; k < (bankSize * 2) - 5; k++)
			{
				if (romData[k] == 0xD6 && romData[k + 1] == (AJG_STATUS_PROG_CHANGE_MIN - 1) && romData[k + 2] == 0x87 && romData[k + 3] == 0x21)
				{
					instrBase = ReadLE16(&romData[k + 4]);
					break;
				}
			}
		}
		printf("  Order lists: %04X %04X %04X, instrument table: %04X\n", seqPtrs[0], seqPtrs[1], seqPtrs[2], instrBase);

		for (curTrack = 0; curTrack < 3; curTrack++)
		{
			patPosM[curTrack] = seqPtrs[curTrack];
			if (seqPtrs[curTrack] != 0 && ReadLE16(&romData[patPosM[curTrack]]) != 0x0000)
			{
				seqPosM[curTrack] = ReadLE16(&romData[patPosM[curTrack]]);
				patStarts[curTrack] = seqPosM[curTrack];
				gotoCnt[curTrack] = 0;
				tracksEnd[curTrack] = 0;
			}
			else
			{
				tracksEnd[curTrack] = 1;
			}
		}

		while (songEnd == 0)
		{
			if (tracksEnd[0] == 1 && tracksEnd[1] == 1 && tracksEnd[2] == 1)
			{
				songEnd = 1;
			}
			for (curTrack = 0; curTrack < 3; curTrack++)
			{
				while (seqTime >= masterDelays[curTrack] && songEnd == 0 && tracksEnd[curTrack] != 1)
				{
					command[0] = romData[seqPosM[curTrack]];
					command[1] = romData[seqPosM[curTrack] + 1];
					command[2] = romData[seqPosM[curTrack] + 2];
					command[3] = romData[seqPosM[curTrack] + 3];

					if (command[0] >= AJG_STATUS_NOTE_MIN && command[0] <= AJG_STATUS_NOTE_MAX)
					{
						if (holdNotes[curTrack] == 1)
						{
							tempPos = AJGWriteNoteEventOff(multiMidData[curTrack], midPosM[curTrack], curNotes[curTrack], curNoteLens[curTrack], curDelays[curTrack], firstNotes[curTrack], curTrack, curInsts[curTrack]);
							holdNotes[curTrack] = 0;
							curDelays[curTrack] = 0;
							midPosM[curTrack] = tempPos;
						}
						curNotes[curTrack] = command[0] - AJG_STATUS_NOTE_MIN + transpose + transposes[curTrack] + 24;
						/*Metal Masters echo: every note goes into the ring buffer*/
						AJGEchoStore(curTrack, command[0]);
						echoNote[curTrack] = command[0];
						if (curTrack == 2 && (drvVers == AJG_VER_POPUP || drvVers == AJG_VER_POPUPU))
						{
							/*Version 1: Ch3 data is written 3 octaves up (period index - 36)*/
							curNotes[curTrack] -= 36;
						}

						/*Note hook (Spirou): the previous note moves to $3C, then on_note runs*/
						if (hookOn[curTrack] == 1)
						{
							hookPrev[curTrack] = hookCur[curTrack];
							hookCur[curTrack] = command[0];
							AJGApplyHookEnv(curTrack, hookNote[curTrack]);
						}

						curVol = AJGNoteVelocity(curTrack);

						if (pitchBend[curTrack] == 1 && firstNotes[curTrack] == 0)
						{
							tempPos = AJGWriteDeltaTime(multiMidData[curTrack], midPosM[curTrack], 0);
							midPosM[curTrack] += tempPos;
							Write8B(&multiMidData[curTrack][midPosM[curTrack]], (0xE0 | curTrack));
							Write8B(&multiMidData[curTrack][midPosM[curTrack] + 1], 0);
							Write8B(&multiMidData[curTrack][midPosM[curTrack] + 2], 0x40);
							Write8B(&multiMidData[curTrack][midPosM[curTrack] + 3], 0);
							midPosM[curTrack] += 3;
							pitchBend[curTrack] = 0;
							firstNotes[curTrack] = 1;
						}

						curVols[curTrack] = curVol;
						tempPos = AJGWriteNoteEventOn(multiMidData[curTrack], midPosM[curTrack], curNotes[curTrack], curNoteLens[curTrack], curDelays[curTrack], firstNotes[curTrack], curTrack, curInsts[curTrack]);
						firstNotes[curTrack] = 0;
						holdNotes[curTrack] = 1;
						midPosM[curTrack] = tempPos;
						curDelays[curTrack] = (curNoteLens[curTrack] * 5);
						masterDelays[curTrack] += (curNoteLens[curTrack] * 5);
						seqPosM[curTrack]++;
					}

					else if (EventMap[command[0]] == AJG_EVENT_UNKNOWN0 || EventMap[command[0]] == AJG_EVENT_NOP)
					{
						seqPosM[curTrack]++;
					}

					else if (EventMap[command[0]] == AJG_EVENT_GLIDE_ON)
					{
						seqPosM[curTrack] += 2;
					}

					else if (EventMap[command[0]] == AJG_EVENT_RELEASE)
					{
						if (drvVers == AJG_VER_POPUP || drvVers == AJG_VER_POPUPU)
						{
							seqPosM[curTrack] += 3;
						}
						else
						{
							if (command[1] != 0x00)
							{
								seqPosM[curTrack] += 3;
							}
							else
							{
								seqPosM[curTrack] += 2;
							}
						}

					}

					else if (EventMap[command[0]] == AJG_EVENT_SLIDE)
					{
						pitchBend[curTrack] = 1;
						seqPosM[curTrack] += 4;
					}

					else if (EventMap[command[0]] == AJG_EVENT_BEND_ON)
					{
						pitchBend[curTrack] = 1;
						if (drvVers == AJG_VER_POPUP || drvVers == AJG_VER_POPUPU)
						{
							seqPosM[curTrack] += 6;
						}
						else
						{
							seqPosM[curTrack] += 3;
						}
					}

					else if (EventMap[command[0]] == AJG_EVENT_BEND_OFF)
					{
						seqPosM[curTrack]++;
					}

					else if (EventMap[command[0]] == AJG_EVENT_VIBRATO_ON)
					{
						seqPosM[curTrack] += 4;
					}

					else if (EventMap[command[0]] == AJG_EVENT_VIBRATO_OFF)
					{
						seqPosM[curTrack]++;
					}

					else if (EventMap[command[0]] == AJG_EVENT_MASK_A)
					{
						seqPosM[curTrack]++;
					}

					else if (EventMap[command[0]] == AJG_EVENT_MASK_B)
					{
						seqPosM[curTrack]++;
					}

					else if (EventMap[command[0]] == AJG_EVENT_MASK_AB)
					{
						seqPosM[curTrack]++;
					}

					else if (EventMap[command[0]] == AJG_EVENT_TIE || EventMap[command[0]] == AJG_EVENT_TIE2)
					{
						/*Note hook (Spirou): on_wait runs, then the previous note ($3C) is played
						as a new note on (with the envelope on_wait set)*/
						if (hookOn[curTrack] == 1)
						{
							AJGApplyHookEnv(curTrack, hookWait[curTrack]);
							if (holdNotes[curTrack] == 1)
							{
								tempPos = AJGWriteNoteEventOff(multiMidData[curTrack], midPosM[curTrack], curNotes[curTrack], curNoteLens[curTrack], curDelays[curTrack], firstNotes[curTrack], curTrack, curInsts[curTrack]);
								midPosM[curTrack] = tempPos;
								curDelays[curTrack] = 0;
							}
							curNotes[curTrack] = hookPrev[curTrack] - AJG_STATUS_NOTE_MIN + transpose + transposes[curTrack] + 24;
							curVol = AJGNoteVelocity(curTrack);
							curVols[curTrack] = curVol;
							tempPos = AJGWriteNoteEventOn(multiMidData[curTrack], midPosM[curTrack], curNotes[curTrack], curNoteLens[curTrack], curDelays[curTrack], firstNotes[curTrack], curTrack, curInsts[curTrack]);
							midPosM[curTrack] = tempPos;
							firstNotes[curTrack] = 0;
							holdNotes[curTrack] = 1;
							curDelays[curTrack] = (curNoteLens[curTrack] * 5);
							masterDelays[curTrack] += (curNoteLens[curTrack] * 5);
							seqPosM[curTrack]++;
						}
						else
						{
							/*Metal Masters echo: the tied tick takes the note stored 3 steps earlier
							(no retrigger; an empty entry keeps the pitch)*/
							tempNote = -1;
							if (echoWr[curTrack] != 0)
							{
								AJGEchoStore(curTrack, echoNote[curTrack]);
								echoNote[curTrack] = echoBuf[curTrack][echoRd[curTrack]];
								if (echoNote[curTrack] != 0)
								{
									tempNote = echoNote[curTrack] - AJG_STATUS_NOTE_MIN + transpose + transposes[curTrack] + 24;
								}
							}

							if (tempNote >= 0 && holdNotes[curTrack] == 1 && tempNote != (int)curNotes[curTrack])
							{
								/*End the held note and continue with the echoed pitch at the same velocity*/
								tempPos = AJGWriteNoteEventOff(multiMidData[curTrack], midPosM[curTrack], curNotes[curTrack], curNoteLens[curTrack], curDelays[curTrack], firstNotes[curTrack], curTrack, curInsts[curTrack]);
								midPosM[curTrack] = tempPos;
								curNotes[curTrack] = tempNote;
								curVol = curVols[curTrack];
								tempPos = AJGWriteNoteEventOn(multiMidData[curTrack], midPosM[curTrack], curNotes[curTrack], curNoteLens[curTrack], 0, firstNotes[curTrack], curTrack, curInsts[curTrack]);
								midPosM[curTrack] = tempPos;
								curDelays[curTrack] = (curNoteLens[curTrack] * 5);
							}
							else
							{
								curDelays[curTrack] += (curNoteLens[curTrack] * 5);
							}
							masterDelays[curTrack] += (curNoteLens[curTrack] * 5);
							seqPosM[curTrack]++;
						}
					}

					else if (EventMap[command[0]] == AJG_EVENT_REST)
					{
						if (holdNotes[curTrack] == 1)
						{
							tempPos = AJGWriteNoteEventOff(multiMidData[curTrack], midPosM[curTrack], curNotes[curTrack], curNoteLens[curTrack], curDelays[curTrack], firstNotes[curTrack], curTrack, curInsts[curTrack]);
							holdNotes[curTrack] = 0;
							curDelays[curTrack] = 0;
							midPosM[curTrack] = tempPos;
						}
						curDelays[curTrack] += (curNoteLens[curTrack] * 5);
						masterDelays[curTrack] += (curNoteLens[curTrack] * 5);
						seqPosM[curTrack]++;
					}

					else if (EventMap[command[0]] == AJG_EVENT_STOP_ALL)
					{
						for (j = 0; j < 3; j++)
						{
							tracksEnd[j] = 1;
						}
						songEnd = 1;
					}

					else if (EventMap[command[0]] == AJG_EVENT_CHORUS_ON)
					{
						seqPosM[curTrack]++;
					}

					else if (EventMap[command[0]] == AJG_EVENT_CHORUS_OFF)
					{
						seqPosM[curTrack]++;
					}

					else if (EventMap[command[0]] == AJG_EVENT_STOP)
					{
						if (inInstrs[curTrack] == 1)
						{
							/*End of an instrument macro: back to the stream*/
							seqPosM[curTrack] = instrRets[curTrack];
							inInstrs[curTrack] = 0;
						}
						else
						{
							tracksEnd[curTrack] = 1;
						}
					}

					else if (EventMap[command[0]] == AJG_EVENT_GLOBAL_TRANSPOSE)
					{
						transpose = (signed char)command[1];
						seqPosM[curTrack] += 2;
					}

					else if (EventMap[command[0]] == AJG_EVENT_NEXT && inInstrs[curTrack] == 1)
					{
						/*NEXT also ends an instrument macro*/
						seqPosM[curTrack] = instrRets[curTrack];
						inInstrs[curTrack] = 0;
					}

					else if (EventMap[command[0]] == AJG_EVENT_ORDER_JUMP)
					{
						/*Order position = w, then NEXT. A jump backwards is a loop: end the track there*/
						jumpPos = ReadLE16(&romData[seqPosM[curTrack] + 1]);
						if (jumpPos <= patPosM[curTrack] || ReadLE16(&romData[jumpPos]) == 0x0000)
						{
							tracksEnd[curTrack] = 1;
						}
						else
						{
							patPosM[curTrack] = jumpPos;
							seqPosM[curTrack] = ReadLE16(&romData[patPosM[curTrack]]);
							patStarts[curTrack] = seqPosM[curTrack];
							gotoCnt[curTrack] = 0;
							inMacros[curTrack] = 0;
						}
					}

					else if (EventMap[command[0]] == AJG_EVENT_NEXT)
					{
						if (inMacros[curTrack] == 0)
						{
							patPosM[curTrack] += 2;
							if ((ReadLE16(&romData[patPosM[curTrack]])) != 0x0000)
							{
								seqPosM[curTrack] = ReadLE16(&romData[patPosM[curTrack]]);
								patStarts[curTrack] = seqPosM[curTrack];
								gotoCnt[curTrack] = 0;
							}
							else
							{
								tracksEnd[curTrack] = 1;
							}
						}
						else
						{
							seqPosM[curTrack] = macros[curTrack][1];
							inMacros[curTrack] = 0;
						}

					}

					else if (EventMap[command[0]] == AJG_EVENT_ATTEN)
					{
						attens[curTrack] = command[1];
						seqPosM[curTrack] += 2;
					}

					else if (EventMap[command[0]] == AJG_EVENT_NOTE_LEN_ABS)
					{
						curNoteLens[curTrack] = command[1];
						seqPosM[curTrack] += 2;
					}

					else if (EventMap[command[0]] == AJG_EVENT_NOTE_OFF)
					{
						if (holdNotes[curTrack] == 1)
						{
							tempPos = AJGWriteNoteEventOff(multiMidData[curTrack], midPosM[curTrack], curNotes[curTrack], curNoteLens[curTrack], curDelays[curTrack], firstNotes[curTrack], curTrack, curInsts[curTrack]);
							holdNotes[curTrack] = 0;
							curDelays[curTrack] = 0;
							midPosM[curTrack] = tempPos;
						}
						curDelays[curTrack] += (curNoteLens[curTrack] * 5);
						masterDelays[curTrack] += (curNoteLens[curTrack] * 5);
						seqPosM[curTrack]++;
					}

					else if (EventMap[command[0]] == AJG_EVENT_NOISE_HIT1)
					{
						AJGDrumHit(masterDelays[curTrack], PopUpHit1Note);
						seqPosM[curTrack]++;
					}

					else if (EventMap[command[0]] == AJG_EVENT_PAN_LR)
					{
						seqPosM[curTrack]++;
					}

					else if (EventMap[command[0]] == AJG_EVENT_PAN_R)
					{
						seqPosM[curTrack]++;
					}

					else if (EventMap[command[0]] == AJG_EVENT_PAN_L)
					{
						seqPosM[curTrack]++;
					}

					else if (EventMap[command[0]] == AJG_EVENT_DUTY1)
					{
						seqPosM[curTrack]++;
					}

					else if (EventMap[command[0]] == AJG_EVENT_DUTY2)
					{
						seqPosM[curTrack]++;
					}

					else if (EventMap[command[0]] == AJG_EVENT_DUTY3)
					{
						seqPosM[curTrack]++;
					}

					else if (EventMap[command[0]] == AJG_EVENT_NOISE_HIT2)
					{
						AJGDrumHit(masterDelays[curTrack], PopUpHit2Note);
						seqPosM[curTrack]++;
					}

					else if (EventMap[command[0]] == AJG_EVENT_PROG_CHANGE)
					{
						curInsts[curTrack] = command[0] - AJG_STATUS_PROG_CHANGE_MIN;
						if (holdNotes[curTrack] != 1)
						{
							firstNotes[curTrack] = 1;
						}
						seqPosM[curTrack]++;

						if (drvVers != AJG_VER_POPUP && drvVers != AJG_VER_POPUPU)
						{
							/*Versions 2 and 3: INSTR switches back to software volume before the macro runs*/
							hwModes[curTrack] = 0;
						}
						else if (curInsts[curTrack] == 2 || curInsts[curTrack] == 3)
						{
							/*Version 1: INSTR 2 and 3 also fire a noise hit*/
							AJGDrumHit(masterDelays[curTrack], PopUpInstrHitNote);
						}

						/*Run the instrument macro (commands only, up to END/NEXT), then return here.
						It can set the length, volume, envelope and start noise.*/
						if (instrBase != 0 && inInstrs[curTrack] == 0)
						{
							instrPtr = ReadLE16(&romData[instrBase + ((curInsts[curTrack] + 1) * 2)]);
							if (instrPtr >= bankSize && instrPtr < (bankSize * 2))
							{
								instrRets[curTrack] = seqPosM[curTrack];
								seqPosM[curTrack] = instrPtr;
								inInstrs[curTrack] = 1;
							}
						}
					}

					else if (EventMap[command[0]] == AJG_EVENT_SFX)
					{
						curDelays[curTrack] += (curNoteLens[curTrack] * 5);
						masterDelays[curTrack] += (curNoteLens[curTrack] * 5);
						seqPosM[curTrack]++;
					}

					else if (EventMap[command[0]] == AJG_EVENT_ARP)
					{
						seqPosM[curTrack]++;
					}

					else if (EventMap[command[0]] == AJG_EVENT_VOL)
					{
						/*Start volume only, the envelope is kept*/
						startVols[curTrack] = command[0] - AJG_STATUS_VOL_MIN;
						seqPosM[curTrack]++;
					}

					else if (EventMap[command[0]] == AJG_EVENT_VOLENV)
					{
						/*Start volume + attack/decay/rates; also back to software volume (version 2)*/
						startVols[curTrack] = command[0] - AJG_STATUS_VOLENV_MIN;
						atkBytes[curTrack] = command[1];
						hwModes[curTrack] = 0;
						seqPosM[curTrack] += 4;
					}

					else if (EventMap[command[0]] == AJG_EVENT_NOTE_LEN)
					{
						curNoteLens[curTrack] = command[0] - AJG_STATUS_NOTE_LEN_MIN + 1;
						seqPosM[curTrack]++;
					}

					else if (EventMap[command[0]] == AJG_EVENT_DRUMS)
					{
						/*DRUMS t, w: one pattern byte every t ticks, the first one on this tick.
						DRUMS 0: off (2 bytes)*/
						if (command[1] != 0x00)
						{
							drumSeqOn = 1;
							drumSeqTempo = command[1];
							drumSeqPat = ReadLE16(&romData[seqPosM[curTrack] + 2]);
							drumSeqPos = 0;
							drumSeqNext = masterDelays[curTrack];
							seqPosM[curTrack] += 4;
						}
						else
						{
							drumSeqOn = 0;
							seqPosM[curTrack] += 2;
						}
					}

					else if (EventMap[command[0]] == AJG_EVENT_HWENV)
					{
						/*Hardware envelope mode: NRx2 = e at each note*/
						hwModes[curTrack] = 1;
						hwEnvs[curTrack] = command[1];
						if (command[2] != 0x00)
						{
							seqPosM[curTrack] += 4;
						}
						else
						{
							seqPosM[curTrack] += 3;
						}
					}

					else if (EventMap[command[0]] == AJG_EVENT_AUTOPAN)
					{
						seqPosM[curTrack] += 2;
					}

					else if (EventMap[command[0]] == AJG_EVENT_AUTODUTY)
					{
						/*Rage Wars line: on the Ch3 page this is WAVE_SEQ w (a wave list, 2 bytes)*/
						if (AJGIsRageLine() && curTrack == 2)
						{
							seqPosM[curTrack] += 3;
						}
						else
						{
							seqPosM[curTrack] += 2;
						}
					}

					else if (EventMap[command[0]] == AJG_EVENT_WAVEFORM)
					{
						seqPosM[curTrack] += 3;
					}

					else if (EventMap[command[0]] == AJG_EVENT_LOCAL_TRANSPOSE)
					{
						transposes[curTrack] = (signed char)command[1];
						seqPosM[curTrack] += 2;
					}

					else if (EventMap[command[0]] == AJG_EVENT_RELEASE)
					{
						seqPosM[curTrack] += 2;
					}

					else if (EventMap[command[0]] == AJG_EVENT_ARP_OFF)
					{
						seqPosM[curTrack]++;
					}

					else if (EventMap[command[0]] == AJG_EVENT_PAT_GOTO)
					{
						/*A loop: a jump back into the current pattern, or a PAT_GOTO already taken
						since the last pattern change. Then end the track there.
						(A jump into an earlier pattern that continues to its NEXT is not a loop.)*/
						jumpPos = ReadLE16(&romData[seqPosM[curTrack] + 1]);
						gotoLoop = 0;
						for (k = 0; k < gotoCnt[curTrack]; k++)
						{
							if (gotoSeen[curTrack][k] == (long)seqPosM[curTrack])
							{
								gotoLoop = 1;
							}
						}
						if ((jumpPos >= patStarts[curTrack] && jumpPos <= (long)seqPosM[curTrack]) || gotoLoop == 1)
						{
							tracksEnd[curTrack] = 1;
						}
						else
						{
							if (gotoCnt[curTrack] < 16)
							{
								gotoSeen[curTrack][gotoCnt[curTrack]++] = seqPosM[curTrack];
							}
							seqPosM[curTrack] = jumpPos;
						}
					}

					else if (EventMap[command[0]] == AJG_EVENT_PAT_CALL)
					{
						macros[curTrack][0] = ReadLE16(&romData[seqPosM[curTrack] + 1]);
						macros[curTrack][1] = seqPosM[curTrack] += 3;
						seqPosM[curTrack] = macros[curTrack][0];
						inMacros[curTrack] = 1;
					}

					else if (EventMap[command[0]] == AJG_EVENT_NOISE_SEQ2)
					{
						AJGDrumHit(masterDelays[curTrack], BJDrumNotes[2]);
						seqPosM[curTrack]++;
					}

					else if (EventMap[command[0]] == AJG_EVENT_NOISE_SEQ3)
					{
						AJGDrumHit(masterDelays[curTrack], BJDrumNotes[3]);
						seqPosM[curTrack]++;
					}

					else if (EventMap[command[0]] == AJG_EVENT_NOISE_HIT7)
					{
						AJGDrumHit(masterDelays[curTrack], BJDrumNotes[7]);
						seqPosM[curTrack]++;
					}



					else if (EventMap[command[0]] == AJG_EVENT_DRUMS_ON)
					{
						drumSeqOn = 1;
						drumSeqTempo = command[1];
						if (drumSeqTempo == 0)
						{
							/*Rage Wars line: tempo 0 means 6; earlier builds count down from 0 (256 ticks)*/
							drumSeqTempo = AJGIsRageLine() ? 6 : 256;
						}
						drumSeqPat = ReadLE16(&romData[seqPosM[curTrack] + 2]);
						drumSeqPos = 0;
						drumSeqNext = masterDelays[curTrack];
						drumLevel = 15;
						seqPosM[curTrack] += 4;
					}

					else if (EventMap[command[0]] == AJG_EVENT_DRUMS_OFF)
					{
						/*Version 3: DRUMS_OFF has no argument*/
						drumSeqOn = 0;
						seqPosM[curTrack]++;
					}

					else if (EventMap[command[0]] == AJG_EVENT_FADE_ON)
					{
						/*FADE speed, table*/
						seqPosM[curTrack] += 4;
					}

					else if (EventMap[command[0]] == AJG_EVENT_FADE_OFF)
					{
						seqPosM[curTrack]++;
					}

					else if (EventMap[command[0]] == AJG_EVENT_CALL_CODE)
					{
						/*Machine code in the song data; in the music these are noise routines*/
						AJGDrumHit(masterDelays[curTrack], AJGCallCodeNote(ReadLE16(&romData[seqPosM[curTrack] + 1])));
						seqPosM[curTrack] += 3;
					}

					else if (EventMap[command[0]] == AJG_EVENT_ENV_DIV)
					{
						seqPosM[curTrack] += 2;
					}

					else if (EventMap[command[0]] == AJG_EVENT_NOTE_PAN)
					{
						seqPosM[curTrack] += 2;
					}

					else if (EventMap[command[0]] == AJG_EVENT_ECHO_ON)
					{
						/*Metal Masters: read index 8, write index 4*/
						echoRd[curTrack] = 8;
						echoWr[curTrack] = 4;
						seqPosM[curTrack]++;
					}

					else if (EventMap[command[0]] == AJG_EVENT_ECHO_OFF)
					{
						echoRd[curTrack] = 0;
						echoWr[curTrack] = 0;
						seqPosM[curTrack]++;
					}

					else if (EventMap[command[0]] == AJG_EVENT_REPEAT_END)
					{
						/*Count - 1; jump back while it is not 0, so the block plays n times*/
						if (repeats[curTrack][1] > 1)
						{
							repeats[curTrack][1]--;
							seqPosM[curTrack] = repeats[curTrack][0];
						}
						else
						{
							repeats[curTrack][1] = 0;
							seqPosM[curTrack]++;
						}
					}

					else if (EventMap[command[0]] == AJG_EVENT_VOL_ABS)
					{
						/*VOL n: start volume (CH3/SFX pages)*/
						startVols[curTrack] = command[1] & 0x0F;
						seqPosM[curTrack] += 2;
					}

					else if (EventMap[command[0]] == AJG_EVENT_SLIDE_UP)
					{
						pitchBend[curTrack] = 1;
						seqPosM[curTrack] += 2;
					}

					else if (EventMap[command[0]] == AJG_EVENT_SLIDE_DOWN)
					{
						pitchBend[curTrack] = 1;
						seqPosM[curTrack] += 2;
					}

					else if (EventMap[command[0]] == AJG_EVENT_REPEAT_START)
					{
						repeats[curTrack][0] = seqPosM[curTrack] + 1;
						repeats[curTrack][1] = command[0] - AJG_STATUS_REPEAT_START_MIN + 2;
						seqPosM[curTrack]++;
					}

					else if (EventMap[command[0]] == AJG_EVENT_NOTE_HOOK)
					{
						/*NOTE_HOOK on_note, on_wait (5 bytes) / NOTE_HOOK 0 (off, 2 bytes).
						Both clear the previous/current note fields ($3C/$3D)*/
						hookPrev[curTrack] = 0;
						hookCur[curTrack] = 0;
						if (command[1] == 0)
						{
							hookOn[curTrack] = 0;
							seqPosM[curTrack] += 2;
						}
						else
						{
							hookOn[curTrack] = 1;
							hookNote[curTrack] = ReadLE16(&romData[seqPosM[curTrack] + 1]);
							hookWait[curTrack] = ReadLE16(&romData[seqPosM[curTrack] + 3]);
							seqPosM[curTrack] += 5;
						}
					}

					else if (EventMap[command[0]] == AJG_EVENT_GLISS1)
					{
						/*Glissando speed (semitones per tick), no argument*/
						seqPosM[curTrack]++;
					}

					else if (EventMap[command[0]] == AJG_EVENT_GLISS2)
					{
						/*Glissando speed (semitones per tick), no argument*/
						seqPosM[curTrack]++;
					}

					else if (EventMap[command[0]] == AJG_EVENT_GLISS3)
					{
						/*Glissando speed (semitones per tick), no argument*/
						seqPosM[curTrack]++;
					}

					else if (EventMap[command[0]] == AJG_EVENT_GLISS_OFF)
					{
						seqPosM[curTrack]++;
					}

					else if (EventMap[command[0]] == AJG_EVENT_PINGPONG_ON)
					{
						seqPosM[curTrack]++;
					}

					else if (EventMap[command[0]] == AJG_EVENT_PINGPONG_OFF)
					{
						seqPosM[curTrack]++;
					}

					else if (EventMap[command[0]] == AJG_EVENT_DUTY4)
					{
						seqPosM[curTrack]++;
					}

					else if (EventMap[command[0]] == AJG_EVENT_ARP_INLINE)
					{
						while (romData[seqPosM[curTrack]] != 0xFF && romData[seqPosM[curTrack]] != 0x6A)
						{
							seqPosM[curTrack]++;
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
			/*Drum sequencer: runs after the channel ticks*/
			while (drumSeqOn == 1 && songEnd == 0 && seqTime >= drumSeqNext)
			{
				if (AJGIsV4())
				{
					AJGDrumSeqStepV4(drumSeqNext);
				}
				else if (drvVers == AJG_VER_PINO || drvVers == AJG_VER_AST || drvVers == AJG_VER_MM)
				{
					AJGDrumSeqStepV3(drumSeqNext);
				}
				else
				{
					AJGDrumSeqStep(drumSeqNext);
				}
			}

			/*Safety: stop before a track buffer runs out*/
			for (k = 0; k < trackCnt; k++)
			{
				if (((k == 3) ? drumMidPos : (long)midPosM[k]) > midLength - 1024)
				{
					printf("  WARNING: song %i is too long for the MIDI buffer, stopped at tick %ld\n", songNum, seqTime / 5);
					songEnd = 1;
					break;
				}
			}

			seqTime += 5;
			ctrlDelay += 5;
		}

		/*Finish the noise track*/
		AJGDrumFlush();
		midPosM[3] = drumMidPos;

		for (curTrack = 0; curTrack < trackCnt; curTrack++)
		{
			if (holdNotes[curTrack] == 1)
			{
				tempPos = AJGWriteNoteEventOff(multiMidData[curTrack], midPosM[curTrack], curNotes[curTrack], curNoteLens[curTrack], curDelays[curTrack], firstNotes[curTrack], curTrack, curInsts[curTrack]);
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
		for (curTrack = 0; curTrack < trackCnt; curTrack++)
		{
			fwrite(multiMidData[curTrack], midPosM[curTrack], 1, mid);
		}

		for (k = 0; k < trackCnt; k++)
		{
			free(multiMidData[k]);
		}
		free(ctrlMidData);
		fclose(mid);


	}

}