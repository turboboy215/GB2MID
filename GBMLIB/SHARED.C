#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stddef.h>
#include <math.h>
#include "3DPOOL.H"
#include "SHARED.H"
#include "AAPCM.H"
#include "ACT.H"
#include "AGENDA.H"
#include "AICOM.H"
#include "AJG.H"
#include "ALLEYWAY.H"
#include "ALTRON.H"
#include "ANIMORPH.H"
#include "ARCHON.H"
#include "ATELIER.H"
#include "ATLUS.H"
#include "AUDIOART.H"
#include "AVM.H"
#include "BEAM.H"
#include "BIONIC.H"
#include "BIOX1.H"
#include "BIOX2.H"
#include "BITS.H"
#include "CANNON.H"
#include "CAPCOM.H"
#include "CARILLON.H"
#include "CHICKEN.H"
#include "CLAB.H"
#include "CLICHE.H"
#include "CLIMAX.H"
#include "CODEMONK.H"
#include "COMPILE.H"
#include "COSMIGO.H"
#include "CUBE.H"
#include "CULTRBRN.H"
#include "DATAEAST.H"
#include "DAVDSHEA.H"
#include "DBZ.H"
#include "DE1.H"
#include "DE2.H"
#include "DISTINCT.H"
#include "DKONG.H"
#include "DSEQ.H"
#include "DW.H"
#include "EASTRDGE.H"
#include "EASTRPCM.H"
#include "EDMAGNIN.H"
#include "EPOCH1.H"
#include "EPOCH2.H"
#include "EHY.H"
#include "EQUIL.H"
#include "FACTOR5.H"
#include "GAMEFRK.H"
#include "GEX.H"
#include "GHX.H"
#include "GHXPCM.H"
#include "GOURLEY.H"
#include "GREMLIN.H"
#include "GRC1.H"
#include "GRC2.H"
#include "HAL.H"
#include "HUDSON.H"
#include "IMAGITEC.H"
#include "IMAGNRNG.H"
#include "IREM.H"
#include "JALECO.H"
#include "JEROTEL.H"
#include "JSAITO.H"
#include "KARMA.H"
#include "KCEK.H"
#include "KCEO.H"
#include "KCEJ.H"
#include "KEMCO.H"
#include "KLAXPCM.H"
#include "KONAMI.H"
#include "KSADA.H"
#include "LEMON.H"
#include "LUFIA.H"
#include "MAKE.H"
#include "MARBLE.H"
#include "MCOOKSEY.H"
#include "MEGAMAN1.H"
#include "MEGAMAN2.H"
#include "MEGAMAN3.H"
#include "MICRO.H"
#include "MIDI.H"
#include "MK4PCM.H"
#include "MMSS.H"
#include "MOLE.H"
#include "MPLAY.H"
#include "MUSICBOX.H"
#include "MUSYX.H"
#include "MWALKER.H"
#include "NAMCO.H"
#include "NATSUME.H"
#include "NBALDWIN.H"
#include "NINTENDO.H"
#include "NOWPRO.H"
#include "NOVA.H"
#include "OCEAN.H"
#include "PARAGON5.H"
#include "PBOX.H"
#include "PCM.H"
#include "POKEPUZ.H"
#include "PROBE.H"
#include "RARE.H"
#include "REALTIME.H"
#include "REEB.H"
#include "ROLAN.H"
#include "SAFFIRE.H"
#include "SANRIO2.H"
#include "SCULPT.H"
#include "SHEEP.H"
#include "SMURFS2.H"
#include "SOURCE1.H"
#include "SOURCE2.H"
#include "SQUARE.H"
#include "SUNSOFT.H"
#include "SWC1.H"
#include "SWC2.H"
#include "SWRACER.H"
#include "TAITO.H"
#include "TARANTLA.H"
#include "TECHNOS.H"
#include "TIERTEX.H"
#include "TITUS1.H"
#include "TITUS2.H"
#include "TOKITORI.H"
#include "TORUS1.H"
#include "TORUS2.H"
#include "TOSE.H"
#include "UBISOFT.H"
#include "UGB.H"
#include "VI.H"
#include "VIGIL8.H"
#include "VV3PCM.H"
#include "WARIOL2.H"
#include "WICKED.H"
#include "WINKYSFT.H"
#include "WIZARD.H"
#include "XANTERA.H"
#include "ZEBCO.H"
#define bankSize 16384

int foundTable = 0;
int curInst = 0;
int curVol = 120;
int curBank = 0;
int multiBanks = 0;

/*Convert little-endian pointer to big-endian*/
unsigned short ReadLE16(unsigned char* Data)
{
	return (Data[0] << 0) | (Data[1] << 8);
}

/*Store big-endian pointer*/
unsigned short ReadBE16(unsigned char* Data)
{
	return (Data[0] << 8) | (Data[1] << 0);
}

void Write8B(unsigned char* buffer, unsigned int value)
{
	buffer[0x00] = value;
}

void WriteBE32(unsigned char* buffer, unsigned long value)
{
	buffer[0x00] = (value & 0xFF000000) >> 24;
	buffer[0x01] = (value & 0x00FF0000) >> 16;
	buffer[0x02] = (value & 0x0000FF00) >> 8;
	buffer[0x03] = (value & 0x000000FF) >> 0;

	return;
}

void WriteBE24(unsigned char* buffer, unsigned long value)
{
	buffer[0x00] = (value & 0xFF0000) >> 16;
	buffer[0x01] = (value & 0x00FF00) >> 8;
	buffer[0x02] = (value & 0x0000FF) >> 0;

	return;
}

void WriteBE16(unsigned char* buffer, unsigned int value)
{
	buffer[0x00] = (value & 0xFF00) >> 8;
	buffer[0x01] = (value & 0x00FF) >> 0;

	return;
}

void WriteLE16(unsigned char* buffer, unsigned int value)
{
	buffer[0x00] = (value & 0x00FF) >> 0;
	buffer[0x01] = (value & 0xFF00) >> 8;

	return;
}

void WriteLE24(unsigned char* buffer, unsigned long value)
{
	buffer[0x00] = (value & 0x0000FF) >> 0;
	buffer[0x01] = (value & 0x00FF00) >> 8;
	buffer[0x02] = (value & 0xFF0000) >> 16;

	return;
}

void WriteLE32(unsigned char* buffer, unsigned long value)
{
	buffer[0x00] = (value & 0x000000FF) >> 0;
	buffer[0x01] = (value & 0x0000FF00) >> 8;
	buffer[0x02] = (value & 0x00FF0000) >> 16;
	buffer[0x03] = (value & 0xFF000000) >> 24;

	return;
}

unsigned int WriteNoteEvent(unsigned char* buffer, unsigned int pos, unsigned int note, int length, int delay, int firstNote, int curChan, int inst)
{
	int deltaValue;
	deltaValue = WriteDeltaTime(buffer, pos, delay);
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

	deltaValue = WriteDeltaTime(buffer, pos, length);
	pos += deltaValue;

	Write8B(&buffer[pos], note);
	pos++;
	Write8B(&buffer[pos], 0);
	pos++;

	return pos;

}

unsigned int WriteNoteEventGen(unsigned char* buffer, unsigned int pos, unsigned int note, int length, int delay, int firstNote, int curChan, int inst)
{
	int deltaValue;
	deltaValue = WriteDeltaTime(buffer, pos, delay);
	pos += deltaValue;

	if (firstNote == 1)
	{
		Write8B(&buffer[pos], 0xC0 | curChan);

		Write8B(&buffer[pos + 1], inst);
		Write8B(&buffer[pos + 2], 0);

		if (curChan == 10)
		{
			Write8B(&buffer[pos + 3], 0x90 | 16);
		}
		else if (curChan == 16)
		{
			Write8B(&buffer[pos + 3], 0x90 | 10);
		}
		else
		{
			Write8B(&buffer[pos + 3], 0x90 | curChan);
		}



		pos += 4;
	}

	Write8B(&buffer[pos], note);
	pos++;
	Write8B(&buffer[pos], curVol);
	pos++;

	deltaValue = WriteDeltaTime(buffer, pos, length);
	pos += deltaValue;

	Write8B(&buffer[pos], note);
	pos++;
	Write8B(&buffer[pos], 0);
	pos++;

	return pos;

}

unsigned int WriteNoteEventPB(unsigned char* buffer, unsigned int pos, unsigned int note, int length, int delay, int firstNote, int curChan, int inst, int progBank)
{
	int deltaValue;
	int midiBank;
	int midiProg;
	int bankChanged;
	unsigned char bankStatus;
	midiBank = inst / 128;
	midiProg = inst % 128;
	bankChanged = (midiBank != progBank);
	deltaValue = WriteDeltaTime(buffer, pos, delay);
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

	deltaValue = WriteDeltaTime(buffer, pos, length);
	pos += deltaValue;

	Write8B(&buffer[pos], note);
	pos++;
	Write8B(&buffer[pos], 0);
	pos++;

	return pos;

}

unsigned int WriteNoteEventPBGen(unsigned char* buffer, unsigned int pos, unsigned int note, int length, int delay, int firstNote, int curChan, int inst, int progBank)
{
	int deltaValue;
	int midiBank;
	int midiProg;
	int bankChanged;
	unsigned char bankStatus;
	midiBank = inst / 128;
	midiProg = inst % 128;
	bankChanged = (midiBank != progBank);
	deltaValue = WriteDeltaTime(buffer, pos, delay);
	pos += deltaValue;

	if (firstNote == 1 || bankChanged == 1)
	{
		if (bankChanged == 1)
		{
			bankStatus = 0xB0 | curChan;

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
		Write8B(&buffer[pos], 0xC0 | curChan);


		Write8B(&buffer[pos + 1], midiProg);
		Write8B(&buffer[pos + 2], 0);

		Write8B(&buffer[pos + 3], 0x90 | curChan);

		pos += 4;
	}

	Write8B(&buffer[pos], note);
	pos++;
	Write8B(&buffer[pos], curVol);
	pos++;

	deltaValue = WriteDeltaTime(buffer, pos, length);
	pos += deltaValue;

	Write8B(&buffer[pos], note);
	pos++;
	Write8B(&buffer[pos], 0);
	pos++;

	return pos;

}

unsigned int WriteNoteEvent45(unsigned char* buffer, unsigned int pos, unsigned int note, int length, int delay, int firstNote, int curChan, int inst)
{
	int deltaValue;
	deltaValue = WriteDeltaTime(buffer, pos, delay);
	pos += deltaValue;

	if (firstNote == 1)
	{
		if (curChan != 3 && curChan != 4)
		{
			Write8B(&buffer[pos], 0xC0 | curChan);
		}
		else
		{
			Write8B(&buffer[pos], 0xC9);
		}

		Write8B(&buffer[pos + 1], inst);
		Write8B(&buffer[pos + 2], 0);

		if (curChan != 3 && curChan != 4)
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

	deltaValue = WriteDeltaTime(buffer, pos, length);
	pos += deltaValue;

	Write8B(&buffer[pos], note);
	pos++;
	Write8B(&buffer[pos], 0);
	pos++;

	return pos;

}

unsigned int WriteNoteEventOnPB(unsigned char* buffer, unsigned int pos, unsigned int note, int length, int delay, int firstNote, int curChan, int inst, int progBank)
{
	int deltaValue;
	int midiBank;
	int midiProg;
	int bankChanged;
	unsigned char bankStatus;
	midiBank = inst / 128;
	midiProg = inst % 128;
	bankChanged = (midiBank != progBank);
	deltaValue = WriteDeltaTime(buffer, pos, delay);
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

unsigned int WriteNoteEventOnPBGen(unsigned char* buffer, unsigned int pos, unsigned int note, int length, int delay, int firstNote, int curChan, int inst, int progBank)
{
	int deltaValue;
	int midiBank;
	int midiProg;
	int bankChanged;
	unsigned char bankStatus;
	midiBank = inst / 128;
	midiProg = inst % 128;
	bankChanged = (midiBank != progBank);
	deltaValue = WriteDeltaTime(buffer, pos, delay);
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
		Write8B(&buffer[pos], 0xC0 | curChan);

		Write8B(&buffer[pos + 1], midiProg);
		Write8B(&buffer[pos + 2], 0);

		Write8B(&buffer[pos + 3], 0x90 | curChan);

		pos += 4;
	}

	Write8B(&buffer[pos], note);
	pos++;
	Write8B(&buffer[pos], curVol);
	pos++;

	return pos;

}


int WriteDeltaTime(unsigned char* buffer, unsigned int pos, unsigned int value)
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

unsigned int WriteNoteEventOn(unsigned char* buffer, unsigned int pos, unsigned int note, int length, int delay, int firstNote, int curChan, int inst)
{
	int deltaValue;
	deltaValue = WriteDeltaTime(buffer, pos, delay);
	pos += deltaValue;

	if (firstNote == 1)
	{
		Write8B(&buffer[pos], 0xC0 | curChan);

		Write8B(&buffer[pos + 1], inst);
		Write8B(&buffer[pos + 2], 0);

		Write8B(&buffer[pos + 3], 0x90 | curChan);

		pos += 4;
	}

	Write8B(&buffer[pos], note);
	pos++;
	Write8B(&buffer[pos], curVol);
	pos++;

	return pos;

}

unsigned int WriteNoteEventOff(unsigned char* buffer, unsigned int pos, unsigned int note, int length, int delay, int firstNote, int curChan, int inst)
{
	int deltaValue;

	deltaValue = WriteDeltaTime(buffer, pos, delay);
	pos += deltaValue;

	Write8B(&buffer[pos], note);
	pos++;
	Write8B(&buffer[pos], 0);
	pos++;
	return pos;
}

unsigned int WriteNoteEventAltOn(unsigned char* buffer, unsigned int pos, unsigned int note, int length, int delay, int firstNote, int curChan, int inst)
{
	int deltaValue;
	deltaValue = WriteDeltaTime(buffer, pos, delay);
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

unsigned int WriteNoteEventAltOff(unsigned char* buffer, unsigned int pos, unsigned int note, int length, int delay, int firstNote, int curChan, int inst)
{
	int deltaValue;

	deltaValue = WriteDeltaTime(buffer, pos, delay);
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

int gbFreq2Note(unsigned int freq)
{
	int note;
	double denom, freq2, midi_f;

	const double CPU = 4194304.0;

	if (freq >= 2048)
	{
		return 127;
	}

	denom = 4.0 * (2048.0 - (double)freq);
	freq = CPU / denom;

	if (freq <= 0.00)
	{
		return 0;
	}

	midi_f = 69.0 + 12.0 * log2(freq / 440.0);
	note = (int)floor(midi_f + 0.5) - 36;

	if (note < 0)
	{
		note = 0;
	}

	if (note > 127)
	{
		note = 127;
	}

	return note;
}

unsigned char gb_read_byte(int bank, int cpu)
{
	unsigned char getChar;
	if (bank != 0)
	{
		fseek(rom, ((0x4000 * (bank - 1)) + cpu), SEEK_SET);
	}
	else
	{
		fseek(rom, cpu, SEEK_SET);
	}

	getChar = fgetc(rom);
	return getChar;
}

/* Simulate RRCA(Rotate Right Circular Accumulator)*/
/* Input: a(0 - 255).Return : (newA & 0xFF) | (carry << 8)*/
int rrca(int a)
{
	a &= 0xFF;
	int carry = a & 1;
	int newA = (a >> 1) | (carry << 7);
	return ((newA & 0xFF) | (carry << 8)) & 0xFF;
}

void gb2MID(FILE* rom, long banks[50], int numBanks, long format, char parameters[4][100])
{
	if (numBanks > 1)
	{
		multiBanks = 1;
	}
	for (curBank = 0; curBank < numBanks; curBank++)
	{
		switch (format)
		{
		case ACT_Japan:
			ACTProc(banks[curBank]);
			break;
		case Agenda:
			AgendaProc(banks[curBank], parameters);
			break;
		case Aicom:
			AicomProc(banks[curBank], parameters);
			break;
		case AJ_Gonzalez:
			AJGProc(banks[curBank], parameters);
			break;
		case Alleyway:
			AlleyProc(banks[curBank]);
			break;
		case Altron:
			AltronProc(banks[curBank], parameters);
			break;
		case archOnPlayer:
			archOnProc(banks[curBank]);
			break;
		case Atelier_Double:
			AtelierProc(banks[curBank], parameters);
			break;
		case Atlus:
			AtlusProc(banks[curBank]);
			break;
		case AudioArts:
			AAProc(banks[curBank]);
			break;
		case AVM:
			AVMProc(banks[curBank], parameters);
			break;
		case Beam_Software:
			BeamProc(banks[curBank]);
			break;
		case Biox_1:
			Biox1Proc(banks[curBank], parameters);
			break;
		case Biox_2:
			Biox2Proc(banks[curBank], parameters);
			break;
		case BITS:
			BITSProc(banks[curBank], parameters);
			break;
		case Cannon_Fodder:
			CannonProc(banks[curBank]);
			break;
		case Capcom:
			CapProc(banks[curBank], parameters);
			break;
		case Carillon_Player:
			CarillonProc(banks[curBank]);
			break;
		case C_lab:
			ClabProc(banks[curBank], parameters);
			break;
		case Climax:
			IMEDProc(parameters);
			break;
		case The_Code_Monkeys:
			CodeMonkProc(parameters);
			break;
		case Codemasters:
			MicroProc(banks[curBank]);
			break;
		case Compile:
			CompileProc(banks[curBank]);
			break;
		case Cosmigo:
			CosmigoProc(banks[curBank]);
			break;
		case Cube:
			CubeProc(banks[curBank], parameters);
			break;
		case Culture_Brain:
			CBProc(banks[curBank], parameters);
			break;
		case Data_East:
			DEastProc(banks[curBank]);
			break;
		case David_Shea:
			DShProc(banks[curBank]);
			break;
		case David_Warhol:
			RTAProc(banks[curBank]);
			break;
		case David_Whittaker:
			DWProc(banks[curBank]);
			break;
		case Digital_Eclipse_1:
			DE1Proc(banks[curBank], parameters);
			break;
		case Digital_Eclipse_2:
			DE2Proc(banks[curBank], parameters);
			break;
		case Distinctive_Software:
			DistProc(banks[curBank], parameters);
			break;
		case Dragon_Ball_Z:
			DBZProc(banks[curBank]);
			break;
		case DSEQ:
			DSEQProc(banks[curBank], parameters);
			break;
		case Ed_Magnin:
			MagninProc(banks[curBank], parameters);
			break;
		case Ei_How_Yang:
			EHYProc(banks[curBank], parameters);
			break;
		case Epoch_1:
			Epoch1Proc(banks[curBank], parameters);
			break;
		case Epoch_2:
			Epoch2Proc(banks[curBank]);
			break;
		case Equilibrium:
			EquilProc(parameters);
			break;
		case Factor_5:
			F5Proc(banks[curBank]);
			break;
		case Fatass:
			AnimorphProc(banks[curBank]);
			break;
		case FIRQ:
			GexProc(banks[curBank]);
			break;
		case Game_Freak:
			GFProc(banks[curBank]);
			break;
		case Gerard_Gourley:
			GourleyProc(parameters);
			break;
		case GHX:
			GHXProc(banks[curBank]);
			break;
		case Graphic_Research_1:
			GRC1Proc(banks[curBank]);
			break;
		case Graphic_Research_2:
			GRC2Proc(banks[curBank]);
			break;
		case Gremlin:
			GremlinProc(banks[curBank]);
			break;
		case HAL_Laboratory:
			HALProc(banks[curBank], parameters);
			break;
		case Hirokazu_Tanaka:
			NintProc(banks[curBank], parameters);
			break;
		case Hiroshi_Wada:
			MM1Proc(banks[curBank]);
			break;
		case Hirotomo_Nakamura:
			MM2Proc(banks[curBank], parameters);
			break;
		case Hudson_Soft:
			HSProc(banks[curBank]);
			break;
		case Imagitec_Design:
			ImagitecProc(banks[curBank], parameters);
			break;
		case Imagineering:
			ImgnProc(banks[curBank]);
			break;
		case Irem:
			IremProc(banks[curBank], parameters);
			break;
		case Jaleco:
			JalecoProc(banks[curBank], parameters);
			break;
		case Junichi_Saito:
			JSaitoProc(banks[curBank]);
			break;
		case Jeroen_Tel:
			JTProc(parameters);
			break;
		case Karma_Studios:
			KarmaProc(banks[curBank]);
			break;
		case KCE_Japan:
			KCEJProc(banks[curBank], parameters);
			break;
		case KCE_Kobe:
			KCEKProc(banks[curBank], parameters);
			break;
		case KCE_Osaka:
			KCEOProc(banks[curBank]);
			break;
		case Kemco:
			KemcoProc(banks[curBank], parameters);
			break;
		case Konami:
			KonProc(banks[curBank], parameters);
			break;
		case Kouji_Murata:
			MM3Proc(banks[curBank], parameters);
			break;
		case Kozue_Ishikawa:
			WL2Proc(banks[curBank]);
			break;
		case Kyouhei_Sada:
			SadaProc(banks[curBank], parameters);
			break;
		case Lemon_Player:
			LemonProc(parameters);
			break;
		case Lucky_Chicken:
			ChickenProc(banks[curBank], parameters);
			break;
		case Lufia:
			LufiaProc(banks[curBank]);
			break;
		case MMSS:
			MMSSProc(banks[curBank], parameters);
			break;
		case Make_Software:
			MakeProc(banks[curBank]);
			break;
		case Marble_Madness:
			MarbleProc(banks[curBank]);
			break;
		case Mark_Cooksey:
			MCProc(banks[curBank]);
			break;
		case Martin_Walker:
			MWProc(banks[curBank]);
			break;
		case MIDI:
			MIDProc();
			break;
		case MPlay:
			MPlayProc(banks[curBank], parameters);
			break;
		case MusicBox:
			MusicBoxProc(banks[curBank], parameters);
			break;
		case MusyX:
			MXProc(banks[curBank], parameters);
			break;
		case Namco:
			NamcoProc(banks[curBank], parameters);
			break;
		case Natsume:
			NatProc(banks[curBank], parameters);
			break;
		case Neil_Baldwin:
			NBProc(banks[curBank]);
			break;
		case Nick_Eastridge:
			NEProc(banks[curBank], parameters);
			break;
		case Nintendo_ST:
			BionicProc(banks[curBank]);
			break;
		case NMK:
			RCProc(banks[curBank]);
			break;
		case Nova:
			NovaProc(banks[curBank], parameters);
			break;
		case Now_Production:
			NowProc(banks[curBank], parameters);
			break;
		case Ocean:
			OcnProc(banks[curBank], parameters);
			break;
		case Pandora_Box:
			PBProc(banks[curBank], parameters);
			break;
		case Paragon_5:
			P5Proc(banks[curBank]);
			break;
		case PCM:
			PCMProc(banks[curBank], parameters);
			break;
		case PCM_AudioArts:
			AAPCMProc(banks[curBank], parameters);
			break;
		case PCM_Eastridge:
			EastrPCMProc(banks[curBank], parameters);
			break;
		case PCM_GHX:
			GHXPCMProc(banks[curBank], parameters);
			break;
		case PCM_Klax:
			KlaxPCMProc(banks[curBank], parameters);
			break;
		case PCM_MK4:
			MK4PCMProc(banks[curBank], parameters);
			break;
		case PCM_Vicarious3:
			VV3PCMProc(banks[curBank], parameters);
			break;
		case PCM_Vigilante_8:
			Vigil8Proc(banks[curBank], parameters);
			break;
		case PCM_Zebco:
			ZebcoProc(banks[curBank], parameters);
			break;
		case Pool_3D:
			Pool3DProc(banks[curBank], parameters);
			break;
		case Probe_Software:
			ProbProc(banks[curBank]);
			break;
		case Puzzle_Challenge:
			PokePuzProc(banks[curBank]);
			break;
		case RARE:
			RAREProc(parameters);
			break;
		case Reeb:
			ReebProc(banks[curBank], parameters);
			break;
		case Saffire:
			SaffireProc(banks[curBank], parameters);
			break;
		case Sanrio_Carnival_2:
			Sanrio2Proc(banks[curBank]);
			break;
		case Sataru_Kurita:
			SWRacerProc(banks[curBank]);
			break;
		case Sculptured_Software:
			SculptProc(banks[curBank], parameters);
			break;
		case Sheep:
			SheepProc(banks[curBank]);
			break;
		case Smurfs_2:
			Smurfs2Proc(banks[curBank]);
			break;
		case Software_Creations1:
			SWC1Proc(banks[curBank], parameters);
			break;
		case Software_Creations2:
			SWC2Proc(banks[curBank]);
			break;
		case Source_1:
			Source1Proc(banks[curBank]);
			break;
		case Source_2:
			Source2Proc(banks[curBank]);
			break;
		case Square:
			SqrProc(banks[curBank]);
			break;
		case Studio_Cliche:
			ClicheProc(banks[curBank], parameters);
			break;
		case Sunsoft:
			SSProc(banks[curBank]);
			break;
		case Taisuke_Araki:
			DKongProc(banks[curBank]);
			break;
		case Taito:
			TaitoProc(banks[curBank], parameters);
			break;
		case Tarantula_Studios:
			TarantulaProc(banks[curBank], parameters);
			break;
		case Taro_Bando:
			MoleProc(banks[curBank]);
			break;
		case Technos_Japan:
			TJProc(banks[curBank]);
			break;
		case Tiertex:
			TTProc(banks[curBank], parameters);
			break;
		case Titus_1:
			Tit1Proc(banks[curBank]);
			break;
		case Titus_2:
			Tit2Proc(banks[curBank], parameters);
			break;
		case Toki_Tori:
			TokiToriProc(banks[curBank]);
			break;
		case Torus_1:
			Torus1Proc(banks[curBank], parameters);
			break;
		case Torus_2:
			Torus2Proc(banks[curBank], parameters);
			break;
		case TOSE:
			TOSEProc(parameters);
			break;
		case Ubi_Soft:
			UbiSoftProc(parameters);
			break;
		case UGB_Player:
			UGBProc(parameters);
			break;
		case Visual_Impact:
			VIProc(banks[curBank], parameters);
			break;
		case Wicked_Witch:
			WickedProc(banks[curBank], parameters);
			break;
		case Winkysoft:
			WinkyProc(banks[curBank]);
			break;
		case Wizard:
			WizardProc(banks[curBank]);
			break;
		case Xantera:
			XanteraProc(banks[curBank], parameters);
			break;
		default:
			MIDProc();
			break;
		}
	}

	if (rom != NULL)
	{
		fclose(rom);
	}
}