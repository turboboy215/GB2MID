#include <stdio.h>

/*Sound engine/format codes*/
#define MIDI					0x00
#define Mark_Cooksey			0x01
#define Tiertex					0x02
#define GHX						0x03
#define AudioArts				0x04
#define Climax					0x05
#define Hirokazu_Tanaka			0x06
#define Martin_Walker			0x07
#define Hiroshi_Wada			0x08
#define David_Whittaker			0x09
#define Paragon_5				0x0B
#define Konami					0x0C
#define David_Warhol			0x0D
#define AJ_Gonzalez				0x0E
#define RARE					0x0F
#define Hirotomo_Nakamura		0x10
#define Kouji_Murata			0x11
#define Capcom					0x12
#define	HAL_Laboratory			0x13
#define Sanrio_Carnival_2		0x14
#define Kozue_Ishikawa			0x15
#define Imagineering			0x16
#define Ocean					0x17
#define Game_Freak				0x18
#define Jeroen_Tel				0x19
#define Technos_Japan			0x1A
#define	NMK						0x1B
#define Probe_Software			0x1C
#define TOSE					0x1D
#define David_Shea				0x1E
#define Natsume					0x1F
#define Beam_Software			0x20
#define Hudson_Soft				0x21
#define MusyX					0x22
#define Sunsoft					0x23
#define Titus_1					0x24
#define Kyouhei_Sada			0x25
#define Titus_2					0x26
#define Square					0x27
#define Digital_Eclipse_1		0x28
#define Lufia					0x29
#define Cube					0x2A
#define MPlay					0x2B
#define Junichi_Saito			0x2C
#define Carillon_Player			0x2D
#define Sheep					0x2E
#define Cosmigo					0x2F
#define Make_Software			0x30
#define Tarantula_Studios		0x31
#define Ed_Magnin				0x32
#define Alleyway				0x33
#define Nova					0x34
#define Cannon_Fodder			0x35
#define Sculptured_Software		0x36
#define Kemco					0x37
#define Neil_Baldwin			0x38
#define Taisuke_Araki			0x39
#define Nick_Eastridge			0x3A
#define Marble_Madness			0x3B
#define Namco					0x3C
#define Now_Production			0x3D
#define Saffire					0x3E
#define DSEQ					0x3F
#define Factor_5				0x40
#define Atlus					0x41
#define The_Code_Monkeys		0x42
#define Taito					0x43
#define ACT_Japan				0x44
#define Winkysoft				0x45
#define Compile					0x46
#define BITS					0x47
#define FIRQ					0x48
#define Aicom					0x49
#define Ei_How_Yang				0x4A
#define Pandora_Box				0x4B
#define Visual_Impact			0x4C
#define Culture_Brain			0x4D
#define Nintendo_ST				0x4E
#define Data_East				0x4F
#define Karma_Studios			0x50
#define MMSS					0x51
#define Software_Creations1		0x52
#define Software_Creations2		0x53
#define Altron					0x54
#define MusicBox				0x55
#define archOnPlayer			0x56
#define KCE_Kobe				0x57
#define KCE_Osaka				0x58
#define KCE_Japan				0x59
#define Equilibrium				0x5A
#define UGB_Player				0x5B
#define Atelier_Double			0x5C
#define Ubi_Soft				0x5D
#define Reeb					0x5E
#define Dragon_Ball_Z			0x5F
#define Torus_1					0x60
#define Torus_2					0x61
#define Wicked_Witch			0x62
#define Graphic_Research_1		0x63
#define Graphic_Research_2		0x64
#define Studio_Cliche			0x65
#define Imagitec_Design			0x66
#define Gremlin					0x67
#define Jaleco					0x68
#define C_lab					0x69
#define PCM						0x6A
#define PCM_Eastridge			0x6B
#define PCM_MK4					0x6C
#define PCM_Klax				0x6D
#define Distinctive_Software	0x6E
#define Pool_3D					0x6F
#define AVM						0x70
#define Smurfs_2				0x71
#define Taro_Bando				0x72
#define Sataru_Kurita			0x73
#define Puzzle_Challenge		0x74
#define PCM_GHX					0x75
#define PCM_AudioArts			0x76
#define PCM_Vigilante_8			0x77
#define PCM_Zebco				0x78
#define PCM_Vicarious3			0x79
#define Digital_Eclipse_2		0x7A
#define Toki_Tori				0x7B
#define Fatass					0x7C
#define Irem					0x7D
#define Biox_1					0x7E
#define Biox_2					0x7F
#define Xantera					0x80
#define Lucky_Chicken			0x81
#define Source_1				0x82
#define Source_2				0x83
#define Epoch_1					0x84
#define Agenda					0x85
#define Wizard					0x86
#define Epoch_2					0x87
#define Lemon_Player			0x88
#define Codemasters				0x89
#define Gerard_Gourley			0x8A

extern FILE * rom, * mid;
extern long masterBank;
extern long banks[50];
extern int i, j, k;
extern char outfile[1000000];
extern int songNum;
extern int foundTable;
extern int curInst;
extern int curVol;
extern long fileSize;
extern int multiBanks;
extern int curBank;

extern unsigned char* romData;
extern unsigned char* exRomData;
extern unsigned char* midData;
extern unsigned char* ctrlMidData;
extern unsigned char* xmData;
extern unsigned char* endData;

extern long midLength;
extern long xmLength;

/*Function prototypes*/
extern unsigned short ReadLE16(unsigned char* Data);
extern unsigned short ReadBE16(unsigned char* Data);
extern void Write8B(unsigned char* buffer, unsigned int value);
extern void WriteBE32(unsigned char* buffer, unsigned long value);
extern void WriteBE24(unsigned char* buffer, unsigned long value);
extern void WriteBE16(unsigned char* buffer, unsigned int value);
extern void WriteLE16(unsigned char* buffer, unsigned int value);
extern void WriteLE24(unsigned char* buffer, unsigned long value);
extern void WriteLE32(unsigned char* buffer, unsigned long value);
extern unsigned int WriteNoteEvent(unsigned char* buffer, unsigned int pos, unsigned int note, int length, int delay, int firstNote, int curChan, int inst);
extern unsigned int WriteNoteEventGen(unsigned char* buffer, unsigned int pos, unsigned int note, int length, int delay, int firstNote, int curChan, int inst);
extern unsigned int WriteNoteEvent45(unsigned char* buffer, unsigned int pos, unsigned int note, int length, int delay, int firstNote, int curChan, int inst);
extern unsigned int WriteNoteEventOn(unsigned char* buffer, unsigned int pos, unsigned int note, int length, int delay, int firstNote, int curChan, int inst);
extern unsigned int WriteNoteEventOff(unsigned char* buffer, unsigned int pos, unsigned int note, int length, int delay, int firstNote, int curChan, int inst);
extern unsigned int WriteNoteEventAltOn(unsigned char* buffer, unsigned int pos, unsigned int note, int length, int delay, int firstNote, int curChan, int inst);
extern unsigned int WriteNoteEventAltOff(unsigned char* buffer, unsigned int pos, unsigned int note, int length, int delay, int firstNote, int curChan, int inst);
extern unsigned int WriteNoteEventOnPB(unsigned char* buffer, unsigned int pos, unsigned int note, int length, int delay, int firstNote, int curChan, int inst, int progBank);
extern unsigned int WriteNoteEventPB(unsigned char* buffer, unsigned int pos, unsigned int note, int length, int delay, int firstNote, int curChan, int inst, int progBank);
extern unsigned int WriteNoteEventPBGen(unsigned char* buffer, unsigned int pos, unsigned int note, int length, int delay, int firstNote, int curChan, int inst, int progBank);
extern int WriteDeltaTime(unsigned char* buffer, unsigned int pos, unsigned int value);
extern int gbFreq2Note(unsigned int freq);
extern unsigned char gb_read_byte(int bank, int cpu);
extern int rrca(int a);
extern void gb2MID(FILE* rom, long banks[50], int numBanks, long format, char parameters[4][100]);