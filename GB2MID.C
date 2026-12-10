/*GB/GBC to MIDI universal converter shell*/
/*By Will Trowbridge*/
/*Portions based on code by ValleyBell*/
/*Uses ZLIB code by ?*/
/*Uses XML-C code by OOXI*/
#include <zlib.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stddef.h>
#include "GB2MID.H"
#include "XML.C"
#include "XML.H"
#include "GBMLIB/SHARED.H"

#define bankSize 16384
FILE* rom, * mid, * xm, * mod, * txt, * raw, * wav, * cfg, *xml;
int masterBank;
int bank;
int banks[50];
char outfile[1000000];
int songPtr;
int songPtrs[4];
char gameCode[5];
char parameters[4][100];
unsigned long crc;
unsigned long hash;
unsigned long tempCrc;
int driver = 0;
int romSize = 0;
unsigned char checksum[2];
int checksumVar;
unsigned int tempCS;
long romTitle;
int gameVer = 0;
int tempSize = 0;
int romMatch = 0;
int i, j, z;
int tempVer = 0;
int part = 0;
int numParts = 0;
long numROMs = 0;
long itemNo;
int charGet = 0;
int numBanks = 0;
int curPartNum = 0;
uint8_t* foundROM;
uint8_t* curPart;
uint8_t* curTempPart;
uint8_t* tempPart;
uint8_t* bankString;
uint8_t* paramString;
uint8_t* formatString;

unsigned static char* romData;
unsigned static char* fullRomData;
unsigned static char* exRomData;
unsigned static char* midData;
unsigned static char* ctrlMidData;
unsigned static char* xmData;
unsigned static char* modData;
unsigned static char* headerBank;

long midLength;
long xmLength;

int main(int args, char* argv[])
{

    crc = crc32(0L, Z_NULL, 0);
    printf("GB2MID: GB/GBC to MIDI/tracker/sample converter\n");
    if (args != 2)
    {
        printf("Usage: GB2MID <rom>\n");
        return -1;
    }
    else
    {
        if ((rom = fopen(argv[1], "rb")) == NULL)
        {
            printf("ERROR: Unable to open file %s!\n", argv[1]);
            exit(1);
        }
        else
        {
            if ((xml = fopen("GAMELIST.XML", "r")) == NULL)
            {
                printf("ERROR: Unable to open game list XML file!\n");
                exit(1);
            }

            /*Get size of ROM file*/
            fseek(rom, 0, SEEK_END);
            romSize = ftell(rom);
            fseek(rom, 0, SEEK_SET);

            fullRomData = (unsigned char*)malloc(romSize);
            fread(fullRomData, 1, romSize, rom);

            /*Get hash of the ROM*/
            crc = crc32(hash, fullRomData, romSize);

            /*Now get some information from the ROM header*/

            /*Get game code (if present)*/
            for (i = 0; i < 4; i++)
            {
                gameCode[i] = fullRomData[i + 0x013F];
            }
            gameCode[4] = 0;

            /*Get global checksum*/
            for (i = 0; i < 2; i++)
            {
                checksum[i] = fullRomData[i + 0x014E];
            }

            checksumVar = checksum[1] + (checksum[0] * 0x100);

            /*Get revision/version*/
            gameVer = fullRomData[0x014C];

            /*Get XML data*/
            struct xml_document* gameList = xml_open_document(xml);
            struct xml_node* root = xml_document_root(gameList);

            /*Get the number of ROMs in the game list*/
            numROMs = (unsigned long)xml_node_children(root);

            for (i = 0; i < numROMs; i++)
            {
                struct xml_node* rootRom = xml_node_child(root, i);
                struct xml_string* rom = xml_node_name(rootRom);

                /*Get XML ROM name*/
                struct xml_node* gameName = xml_node_child(rootRom, 0);
                struct xml_string* gameNameText = xml_node_content(gameName);
                uint8_t* xmlName = calloc(xml_string_length(gameNameText) + 1, sizeof(uint8_t));
                xml_string_copy(gameNameText, xmlName, xml_string_length(gameNameText));
                tempSize = strlen(xmlName);
                xmlName[tempSize] = 0;

                /*Get XML ROM game code*/
                struct xml_node* gameCodeVar = xml_node_child(rootRom, 1);
                struct xml_string* gameCodeText = xml_node_content(gameCodeVar);
                uint8_t* xmlGameCode = calloc(xml_string_length(gameCodeText) + 1, sizeof(uint8_t));
                xml_string_copy(gameCodeText, xmlGameCode, xml_string_length(gameCodeText));
                tempSize = strlen(xmlGameCode);
                xmlGameCode[tempSize] = 0;

                /*Get XML ROM version/revision*/
                struct xml_node* gameRev = xml_node_child(rootRom, 2);
                struct xml_string* gameRevText = xml_node_content(gameRev);
                uint8_t* xmlRev = calloc(xml_string_length(gameRevText) + 1, sizeof(uint8_t));
                xml_string_copy(gameRevText, xmlRev, xml_string_length(gameRevText));
                tempSize = strlen(xmlRev);
                xmlRev[tempSize] = 0;

                /*Get XML ROM checksum (global)*/
                struct xml_node* gameChecksum = xml_node_child(rootRom, 3);
                struct xml_string* gameCSText = xml_node_content(gameChecksum);
                uint8_t* xmlChecksum = calloc(xml_string_length(gameCSText) + 1, sizeof(uint8_t));
                xml_string_copy(gameCSText, xmlChecksum, xml_string_length(gameCSText));
                tempSize = strlen(xmlChecksum);
                xmlChecksum[tempSize] = 0;

                /*Get XML ROM hash (CRC32)*/
                struct xml_node* gameCrc = xml_node_child(rootRom, 4);
                struct xml_string* gameCrcText = xml_node_content(gameCrc);
                uint8_t* xmlCrc = calloc(xml_string_length(gameCrcText) + 1, sizeof(uint8_t));
                xml_string_copy(gameCrcText, xmlCrc, xml_string_length(gameCrcText));
                tempSize = strlen(xmlCrc);
                xmlCrc[tempSize] = 0;

                /*Get XML ROM sound engine/format*/
                struct xml_node* gameFormat = xml_node_child(rootRom, 5);
                struct xml_string* gameFormatText = xml_node_content(gameFormat);
                uint8_t* xmlFormat = calloc(xml_string_length(gameFormatText) + 1, sizeof(uint8_t));
                xml_string_copy(gameFormatText, xmlFormat, xml_string_length(gameFormatText));
                tempSize = strlen(xmlFormat);
                xmlFormat[tempSize] = 0;

                /*Get XML ROM part*/
                struct xml_node* gamePart = xml_node_child(rootRom, 6);
                struct xml_string* gamePartText = xml_node_content(gamePart);
                uint8_t* xmlPart = calloc(xml_string_length(gamePartText) + 1, sizeof(uint8_t));
                xml_string_copy(gamePartText, xmlPart, xml_string_length(gamePartText));
                tempSize = strlen(xmlPart);
                xmlPart[tempSize] = 0;

                /*Get XML ROM banks*/
                struct xml_node* gameBanks = xml_node_child(rootRom, 7);
                struct xml_string* gameBanksText = xml_node_content(gameBanks);
                uint8_t* xmlBanks = calloc(xml_string_length(gameBanksText) + 1, sizeof(uint8_t));
                xml_string_copy(gameBanksText, xmlBanks, xml_string_length(gameBanksText));
                tempSize = strlen(xmlBanks);
                xmlBanks[tempSize] = 0;

                /*Get XML ROM parameters*/
                struct xml_node* gameParameters = xml_node_child(rootRom, 8);
                struct xml_string* gameParamText = xml_node_content(gameParameters);
                uint8_t* xmlParameters = calloc(xml_string_length(gameParamText) + 1, sizeof(uint8_t));
                xml_string_copy(gameParamText, xmlParameters, xml_string_length(gameParamText));
                tempSize = strlen(xmlParameters);
                xmlParameters[tempSize] = 0;

                /*Check values*/
                tempCrc = strtoul(xmlCrc, NULL, 16);
                tempCS = strtoul(xmlChecksum, NULL, 16);
                tempVer = strtoul(xmlRev, NULL, 16);

                /*Check if the ROM matches the current XML entry*/

                /*First, check the CRC32 hash*/
                if (crc == tempCrc)
                {
                    romMatch = 1;
                    foundROM = xmlName;
                    itemNo = i;
                    curPart = xmlPart;
                    bankString = xmlBanks;
                    paramString = xmlParameters;
                    formatString = xmlFormat;
                    break;
                }
            }

            /*If no match, then check the checksum*/
            if (romMatch < 1)
            {
                for (i = 0; i < numROMs; i++)
                {
                    struct xml_node* rootRom = xml_node_child(root, i);
                    struct xml_string* rom = xml_node_name(rootRom);

                    /*Get XML ROM name*/
                    struct xml_node* gameName = xml_node_child(rootRom, 0);
                    struct xml_string* gameNameText = xml_node_content(gameName);
                    uint8_t* xmlName = calloc(xml_string_length(gameNameText) + 1, sizeof(uint8_t));
                    xml_string_copy(gameNameText, xmlName, xml_string_length(gameNameText));
                    tempSize = strlen(xmlName);
                    xmlName[tempSize] = 0;

                    /*Get XML ROM game code*/
                    struct xml_node* gameCodeVar = xml_node_child(rootRom, 1);
                    struct xml_string* gameCodeText = xml_node_content(gameCodeVar);
                    uint8_t* xmlGameCode = calloc(xml_string_length(gameCodeText) + 1, sizeof(uint8_t));
                    xml_string_copy(gameCodeText, xmlGameCode, xml_string_length(gameCodeText));
                    tempSize = strlen(xmlGameCode);
                    xmlGameCode[tempSize] = 0;

                    /*Get XML ROM version/revision*/
                    struct xml_node* gameRev = xml_node_child(rootRom, 2);
                    struct xml_string* gameRevText = xml_node_content(gameRev);
                    uint8_t* xmlRev = calloc(xml_string_length(gameRevText) + 1, sizeof(uint8_t));
                    xml_string_copy(gameRevText, xmlRev, xml_string_length(gameRevText));
                    tempSize = strlen(xmlRev);
                    xmlRev[tempSize] = 0;

                    /*Get XML ROM checksum (global)*/
                    struct xml_node* gameChecksum = xml_node_child(rootRom, 3);
                    struct xml_string* gameCSText = xml_node_content(gameChecksum);
                    uint8_t* xmlChecksum = calloc(xml_string_length(gameCSText) + 1, sizeof(uint8_t));
                    xml_string_copy(gameCSText, xmlChecksum, xml_string_length(gameCSText));
                    tempSize = strlen(xmlChecksum);
                    xmlChecksum[tempSize] = 0;

                    /*Get XML ROM hash (CRC32)*/
                    struct xml_node* gameCrc = xml_node_child(rootRom, 4);
                    struct xml_string* gameCrcText = xml_node_content(gameCrc);
                    uint8_t* xmlCrc = calloc(xml_string_length(gameCrcText) + 1, sizeof(uint8_t));
                    xml_string_copy(gameCrcText, xmlCrc, xml_string_length(gameCrcText));
                    tempSize = strlen(xmlCrc);
                    xmlCrc[tempSize] = 0;

                    /*Get XML ROM sound engine/format*/
                    struct xml_node* gameFormat = xml_node_child(rootRom, 5);
                    struct xml_string* gameFormatText = xml_node_content(gameFormat);
                    uint8_t* xmlFormat = calloc(xml_string_length(gameFormatText) + 1, sizeof(uint8_t));
                    xml_string_copy(gameFormatText, xmlFormat, xml_string_length(gameFormatText));
                    tempSize = strlen(xmlFormat);
                    xmlFormat[tempSize] = 0;

                    /*Get XML ROM part*/
                    struct xml_node* gamePart = xml_node_child(rootRom, 6);
                    struct xml_string* gamePartText = xml_node_content(gamePart);
                    uint8_t* xmlPart = calloc(xml_string_length(gamePartText) + 1, sizeof(uint8_t));
                    xml_string_copy(gamePartText, xmlPart, xml_string_length(gamePartText));
                    tempSize = strlen(xmlPart);
                    xmlPart[tempSize] = 0;

                    /*Get XML ROM banks*/
                    struct xml_node* gameBanks = xml_node_child(rootRom, 7);
                    struct xml_string* gameBanksText = xml_node_content(gameBanks);
                    uint8_t* xmlBanks = calloc(xml_string_length(gameBanksText) + 1, sizeof(uint8_t));
                    xml_string_copy(gameBanksText, xmlBanks, xml_string_length(gameBanksText));
                    tempSize = strlen(xmlBanks);
                    xmlBanks[tempSize] = 0;

                    /*Get XML ROM parameters*/
                    struct xml_node* gameParameters = xml_node_child(rootRom, 8);
                    struct xml_string* gameParamText = xml_node_content(gameParameters);
                    uint8_t* xmlParameters = calloc(xml_string_length(gameParamText) + 1, sizeof(uint8_t));
                    xml_string_copy(gameParamText, xmlParameters, xml_string_length(gameParamText));
                    tempSize = strlen(xmlParameters);
                    xmlParameters[tempSize] = 0;

                    /*Check values*/
                    tempCrc = strtoul(xmlCrc, NULL, 16);
                    tempCS = strtoul(xmlChecksum, NULL, 16);
                    tempVer = strtoul(xmlRev, NULL, 16);

                    /*Check if the ROM matches the current XML entry*/
                    if (checksumVar == tempCS)
                    {
                        romMatch = 2;
                        foundROM = xmlName;
                        itemNo = i;
                        curPart = xmlPart;
                        bankString = xmlBanks;
                        paramString = xmlParameters;
                        formatString = xmlFormat;
                        break;
                    }
                }
            }

            /*If again no match, then check the game code*/
            if (romMatch < 1)
            {
                for (i = 0; i < numROMs; i++)
                {
                    struct xml_node* rootRom = xml_node_child(root, i);
                    struct xml_string* rom = xml_node_name(rootRom);

                    /*Get XML ROM name*/
                    struct xml_node* gameName = xml_node_child(rootRom, 0);
                    struct xml_string* gameNameText = xml_node_content(gameName);
                    uint8_t* xmlName = calloc(xml_string_length(gameNameText) + 1, sizeof(uint8_t));
                    xml_string_copy(gameNameText, xmlName, xml_string_length(gameNameText));
                    tempSize = strlen(xmlName);
                    xmlName[tempSize] = 0;

                    /*Get XML ROM game code*/
                    struct xml_node* gameCodeVar = xml_node_child(rootRom, 1);
                    struct xml_string* gameCodeText = xml_node_content(gameCodeVar);
                    uint8_t* xmlGameCode = calloc(xml_string_length(gameCodeText) + 1, sizeof(uint8_t));
                    xml_string_copy(gameCodeText, xmlGameCode, xml_string_length(gameCodeText));
                    tempSize = strlen(xmlGameCode);
                    xmlGameCode[tempSize] = 0;

                    /*Get XML ROM version/revision*/
                    struct xml_node* gameRev = xml_node_child(rootRom, 2);
                    struct xml_string* gameRevText = xml_node_content(gameRev);
                    uint8_t* xmlRev = calloc(xml_string_length(gameRevText) + 1, sizeof(uint8_t));
                    xml_string_copy(gameRevText, xmlRev, xml_string_length(gameRevText));
                    tempSize = strlen(xmlRev);
                    xmlRev[tempSize] = 0;

                    /*Get XML ROM checksum (global)*/
                    struct xml_node* gameChecksum = xml_node_child(rootRom, 3);
                    struct xml_string* gameCSText = xml_node_content(gameChecksum);
                    uint8_t* xmlChecksum = calloc(xml_string_length(gameCSText) + 1, sizeof(uint8_t));
                    xml_string_copy(gameCSText, xmlChecksum, xml_string_length(gameCSText));
                    tempSize = strlen(xmlChecksum);
                    xmlChecksum[tempSize] = 0;

                    /*Get XML ROM hash (CRC32)*/
                    struct xml_node* gameCrc = xml_node_child(rootRom, 4);
                    struct xml_string* gameCrcText = xml_node_content(gameCrc);
                    uint8_t* xmlCrc = calloc(xml_string_length(gameCrcText) + 1, sizeof(uint8_t));
                    xml_string_copy(gameCrcText, xmlCrc, xml_string_length(gameCrcText));
                    tempSize = strlen(xmlCrc);
                    xmlCrc[tempSize] = 0;

                    /*Get XML ROM sound engine/format*/
                    struct xml_node* gameFormat = xml_node_child(rootRom, 5);
                    struct xml_string* gameFormatText = xml_node_content(gameFormat);
                    uint8_t* xmlFormat = calloc(xml_string_length(gameFormatText) + 1, sizeof(uint8_t));
                    xml_string_copy(gameFormatText, xmlFormat, xml_string_length(gameFormatText));
                    tempSize = strlen(xmlFormat);
                    xmlFormat[tempSize] = 0;

                    /*Get XML ROM part*/
                    struct xml_node* gamePart = xml_node_child(rootRom, 6);
                    struct xml_string* gamePartText = xml_node_content(gamePart);
                    uint8_t* xmlPart = calloc(xml_string_length(gamePartText) + 1, sizeof(uint8_t));
                    xml_string_copy(gamePartText, xmlPart, xml_string_length(gamePartText));
                    tempSize = strlen(xmlPart);
                    xmlPart[tempSize] = 0;

                    /*Get XML ROM banks*/
                    struct xml_node* gameBanks = xml_node_child(rootRom, 7);
                    struct xml_string* gameBanksText = xml_node_content(gameBanks);
                    uint8_t* xmlBanks = calloc(xml_string_length(gameBanksText) + 1, sizeof(uint8_t));
                    xml_string_copy(gameBanksText, xmlBanks, xml_string_length(gameBanksText));
                    tempSize = strlen(xmlBanks);
                    xmlBanks[tempSize] = 0;

                    /*Get XML ROM parameters*/
                    struct xml_node* gameParameters = xml_node_child(rootRom, 8);
                    struct xml_string* gameParamText = xml_node_content(gameParameters);
                    uint8_t* xmlParameters = calloc(xml_string_length(gameParamText) + 1, sizeof(uint8_t));
                    xml_string_copy(gameParamText, xmlParameters, xml_string_length(gameParamText));
                    tempSize = strlen(xmlParameters);
                    xmlParameters[tempSize] = 0;

                    /*Check values*/
                    tempCrc = strtoul(xmlCrc, NULL, 16);
                    tempCS = strtoul(xmlChecksum, NULL, 16);
                    tempVer = strtoul(xmlRev, NULL, 16);

                    /*Check if the ROM matches the current XML entry*/
                    if (!strcmp(xmlGameCode, gameCode) && gameCode[0] != 0)
                    {
                        romMatch = 2;
                        foundROM = xmlName;
                        itemNo = i;
                        curPart = xmlPart;
                        bankString = xmlBanks;
                        paramString = xmlParameters;
                        formatString = xmlFormat;
                        break;
                    }
                }
            }



            if (romMatch == 1)
            {
                printf("Identified ROM: \"%s\"\n", foundROM);
            }

            else if (romMatch == 2)
            {
                printf("Exact match not found. Using close match: \"%s\"\n", foundROM);
            }

            else
            {
                printf("ERROR: Unknown or unsupported ROM!\n");
                exit(-1);
            }

            /*Get the bank information*/
            i = 0;
            j = 0;
            z = 0;

            curTempPart = malloc(sizeof(unsigned int));
            while (bankString[i] != 0)
            {
                if (bankString[i] != ',')
                {
                    curTempPart[j] = bankString[i];
                    j++;
                    i++;
                }
                else if (bankString[i] == ',')
                {
                    curTempPart[j] = 0;
                    banks[z] = strtoul(curTempPart, NULL, 16);
                    numBanks++;
                    j = 0;
                    z++;
                    i++;
                }
            }
            curTempPart[j] = 0;
            banks[z] = strtoul(curTempPart, NULL, 16);
            numBanks++;

            /*If there are multiple "part" options available...*/
            /*First, get the total number of options*/
            if (curPart[0] != 0)
            {
                i = 0;
                curTempPart = malloc(sizeof(unsigned int));
                while (curPart[i + 2] != '=')
                {
                    curTempPart[i] = curPart[i + 2];
                    i++;
                }
                curTempPart[i] = 0;
                numParts = strtoul(curTempPart, NULL, 16);

                /*Prompt the user to select an option*/
                printf("%i part options are available. Please select one of the following choices:\n", numParts);

                curTempPart = malloc(sizeof(unsigned int));
                /*Now extract the information*/
                for (i = 0; i < numParts; i++)
                {
                    struct xml_node* rootRom = xml_node_child(root, itemNo + i);
                    struct xml_string* rom = xml_node_name(rootRom);

                    /*Get XML ROM part*/
                    struct xml_node* gamePart = xml_node_child(rootRom, 6);
                    struct xml_string* gamePartText = xml_node_content(gamePart);
                    uint8_t* xmlPart = calloc(xml_string_length(gamePartText) + 1, sizeof(uint8_t));
                    xml_string_copy(gamePartText, xmlPart, xml_string_length(gamePartText));
                    tempSize = strlen(xmlPart);
                    xmlPart[tempSize] = 0;

                    j = 0;
                    while (xmlPart[j] != '=')
                    {
                        j++;
                    }

                    z = 0;
                    curTempPart = xmlPart + j + 1;
                    printf("%i: %s\n", (i + 1), curTempPart);
                }

                scanf("%d", &charGet);

                if (charGet > numParts || charGet < 1)
                {
                    printf("ERROR: Invalid argument!\n");
                    exit(1);
                }

                /*Get the current part's XML data*/
                struct xml_node* rootRom = xml_node_child(root, itemNo + (charGet - 1));
                struct xml_string* rom = xml_node_name(rootRom);

                /*Get XML ROM name*/
                struct xml_node* gameName = xml_node_child(rootRom, 0);
                struct xml_string* gameNameText = xml_node_content(gameName);
                uint8_t* xmlName = calloc(xml_string_length(gameNameText) + 1, sizeof(uint8_t));
                xml_string_copy(gameNameText, xmlName, xml_string_length(gameNameText));
                tempSize = strlen(xmlName);
                xmlName[tempSize] = 0;

                /*Get XML ROM game code*/
                struct xml_node* gameCodeVar = xml_node_child(rootRom, 1);
                struct xml_string* gameCodeText = xml_node_content(gameCodeVar);
                uint8_t* xmlGameCode = calloc(xml_string_length(gameCodeText) + 1, sizeof(uint8_t));
                xml_string_copy(gameCodeText, xmlGameCode, xml_string_length(gameCodeText));
                tempSize = strlen(xmlGameCode);
                xmlGameCode[tempSize] = 0;

                /*Get XML ROM version/revision*/
                struct xml_node* gameRev = xml_node_child(rootRom, 2);
                struct xml_string* gameRevText = xml_node_content(gameRev);
                uint8_t* xmlRev = calloc(xml_string_length(gameRevText) + 1, sizeof(uint8_t));
                xml_string_copy(gameRevText, xmlRev, xml_string_length(gameRevText));
                tempSize = strlen(xmlRev);
                xmlRev[tempSize] = 0;

                /*Get XML ROM checksum (global)*/
                struct xml_node* gameChecksum = xml_node_child(rootRom, 3);
                struct xml_string* gameCSText = xml_node_content(gameChecksum);
                uint8_t* xmlChecksum = calloc(xml_string_length(gameCSText) + 1, sizeof(uint8_t));
                xml_string_copy(gameCSText, xmlChecksum, xml_string_length(gameCSText));
                tempSize = strlen(xmlChecksum);
                xmlChecksum[tempSize] = 0;

                /*Get XML ROM hash (CRC32)*/
                struct xml_node* gameCrc = xml_node_child(rootRom, 4);
                struct xml_string* gameCrcText = xml_node_content(gameCrc);
                uint8_t* xmlCrc = calloc(xml_string_length(gameCrcText) + 1, sizeof(uint8_t));
                xml_string_copy(gameCrcText, xmlCrc, xml_string_length(gameCrcText));
                tempSize = strlen(xmlCrc);
                xmlCrc[tempSize] = 0;

                /*Get XML ROM sound engine/format*/
                struct xml_node* gameFormat = xml_node_child(rootRom, 5);
                struct xml_string* gameFormatText = xml_node_content(gameFormat);
                uint8_t* xmlFormat = calloc(xml_string_length(gameFormatText) + 1, sizeof(uint8_t));
                xml_string_copy(gameFormatText, xmlFormat, xml_string_length(gameFormatText));
                tempSize = strlen(xmlFormat);
                xmlFormat[tempSize] = 0;

                /*Get XML ROM part*/
                struct xml_node* gamePart = xml_node_child(rootRom, 6);
                struct xml_string* gamePartText = xml_node_content(gamePart);
                uint8_t* xmlPart = calloc(xml_string_length(gamePartText) + 1, sizeof(uint8_t));
                xml_string_copy(gamePartText, xmlPart, xml_string_length(gamePartText));
                tempSize = strlen(xmlPart);
                xmlPart[tempSize] = 0;

                /*Get XML ROM banks*/
                struct xml_node* gameBanks = xml_node_child(rootRom, 7);
                struct xml_string* gameBanksText = xml_node_content(gameBanks);
                uint8_t* xmlBanks = calloc(xml_string_length(gameBanksText) + 1, sizeof(uint8_t));
                xml_string_copy(gameBanksText, xmlBanks, xml_string_length(gameBanksText));
                tempSize = strlen(xmlBanks);
                xmlBanks[tempSize] = 0;

                /*Get XML ROM parameters*/
                struct xml_node* gameParameters = xml_node_child(rootRom, 8);
                struct xml_string* gameParamText = xml_node_content(gameParameters);
                uint8_t* xmlParameters = calloc(xml_string_length(gameParamText) + 1, sizeof(uint8_t));
                xml_string_copy(gameParamText, xmlParameters, xml_string_length(gameParamText));
                tempSize = strlen(xmlParameters);
                xmlParameters[tempSize] = 0;

                bankString = xmlBanks;
                paramString = xmlParameters;
                formatString = xmlFormat;

                /*Get the bank information*/
                numBanks = 0;
                i = 0;
                j = 0;
                z = 0;

                curTempPart = malloc(sizeof(unsigned int));
                while (bankString[i] != 0)
                {
                    if (bankString[i] != ',')
                    {
                        curTempPart[j] = bankString[i];
                        j++;
                        i++;
                    }
                    else if (bankString[i] == ',')
                    {
                        curTempPart[j] = 0;
                        banks[z] = strtoul(curTempPart, NULL, 16);
                        numBanks++;
                        j = 0;
                        z++;
                        i++;
                    }
                }
                curTempPart[j] = 0;
                banks[z] = strtoul(curTempPart, NULL, 16);
                numBanks++;

            }

            /*Now parse the sound engine/format*/
            if (!strcmp(formatString, "ACT_Japan"))
            {
                driver = ACT_Japan;
            }
            else if (!strcmp(formatString, "Agenda"))
            {
                driver = Agenda;
            }
            else if (!strcmp(formatString, "Aicom"))
            {
                driver = Aicom;
            }
            else if (!strcmp(formatString, "AJ_Gonzalez"))
            {
                driver = AJ_Gonzalez;
            }
            else if (!strcmp(formatString, "Alleyway"))
            {
                driver = Alleyway;
            }
            else if (!strcmp(formatString, "Altron"))
            {
                driver = Altron;
            }
            else if (!strcmp(formatString, "archOnPlayer"))
            {
                driver = archOnPlayer;
            }
            else if (!strcmp(formatString, "Atelier_Double"))
            {
				driver = Atelier_Double;
            }
            else if (!strcmp(formatString, "Atlus"))
            {
                driver = Atlus;
            }
            else if (!strcmp(formatString, "AudioArts"))
            {
                driver = AudioArts;
            }
            else if (!strcmp(formatString, "AVM"))
            {
                driver = AVM;
            }
            else if (!strcmp(formatString, "Beam_Software"))
            {
                driver = Beam_Software;
            }
            else if (!strcmp(formatString, "Biox_1"))
            {
                driver = Biox_1;
            }
            else if (!strcmp(formatString, "Biox_2"))
            {
                driver = Biox_2;
            }
            else if (!strcmp(formatString, "BITS"))
            {
                driver = BITS;
            }
            else if (!strcmp(formatString, "Capcom"))
            {
                driver = Capcom;
            }
            else if (!strcmp(formatString, "Cannon_Fodder"))
            {
                driver = Cannon_Fodder;
            }
            else if (!strcmp(formatString, "Carillon_Player"))
            {
                driver = Carillon_Player;
            }
            else if (!strcmp(formatString, "C_lab"))
            {
                driver = C_lab;
            }
            else if (!strcmp(formatString, "Climax"))
            {
                driver = Climax;
            }
            else if (!strcmp(formatString, "The_Code_Monkeys"))
            {
                driver = The_Code_Monkeys;
            }
            else if (!strcmp(formatString, "Codemasters"))
            {
                driver = Codemasters;
            }
            else if (!strcmp(formatString, "Compile"))
            {
                driver = Compile;
            }
            else if (!strcmp(formatString, "Cosmigo"))
            {
                driver = Cosmigo;
            }
            else if (!strcmp(formatString, "Cube"))
            {
                driver = Cube;
            }
            else if (!strcmp(formatString, "Culture_Brain"))
            {
                driver = Culture_Brain;
            }
            else if (!strcmp(formatString, "Data_East"))
            {
                driver = Data_East;
            }
            else if (!strcmp(formatString, "David_Shea"))
            {
                driver = David_Shea;
            }
            else if (!strcmp(formatString, "David_Warhol"))
            {
                driver = David_Warhol;
            }
            else if (!strcmp(formatString, "David_Whittaker"))
            {
                driver = David_Whittaker;
            }
            else if (!strcmp(formatString, "Digital_Eclipse_1"))
            {
                driver = Digital_Eclipse_1;
            }
            else if (!strcmp(formatString, "Digital_Eclipse_2"))
            {
                driver = Digital_Eclipse_2;
            }
            else if (!strcmp(formatString, "Distinctive_Software"))
            {
                driver = Distinctive_Software;
            }
            else if (!strcmp(formatString, "Dragon_Ball_Z"))
            {
                driver = Dragon_Ball_Z;
            }
            else if (!strcmp(formatString, "DSEQ"))
            {
                driver = DSEQ;
            }
            else if (!strcmp(formatString, "Ed_Magnin"))
            {
                driver = Ed_Magnin;
            }
            else if (!strcmp(formatString, "Ei_How_Yang"))
            {
                driver = Ei_How_Yang;
            }
            else if (!strcmp(formatString, "Epoch_1"))
            {
                driver = Epoch_1;
            }
            else if (!strcmp(formatString, "Epoch_2"))
            {
                driver = Epoch_2;
            }
            else if (!strcmp(formatString, "Equilibrium"))
            {
                driver = Equilibrium;
            }
            else if (!strcmp(formatString, "Factor_5"))
            {
                driver = Factor_5;
            }
            else if (!strcmp(formatString, "Fatass"))
            {
                driver = Fatass;
            }
            else if (!strcmp(formatString, "FIRQ"))
            {
                driver = FIRQ;
            }
            else if (!strcmp(formatString, "Game_Freak"))
            {
                driver = Game_Freak;
            }
            else if (!strcmp(formatString, "Gerard_Gourley"))
            {
                driver = Gerard_Gourley;
            }
            else if (!strcmp(formatString, "GHX"))
            {
                driver = GHX;
            }
            else if (!strcmp(formatString, "Graphic_Research_1"))
            {
                driver = Graphic_Research_1;
            }
            else if (!strcmp(formatString, "Graphic_Research_2"))
            {
                driver = Graphic_Research_2;
            }
            else if (!strcmp(formatString, "Gremlin"))
            {
                driver = Gremlin;
            }
            else if (!strcmp(formatString, "HAL_Laboratory"))
            {
                driver = HAL_Laboratory;
            }
            else if (!strcmp(formatString, "Hirokazu_Tanaka"))
            {
                driver = Hirokazu_Tanaka;
            }
            else if (!strcmp(formatString, "Hiroshi_Wada"))
            {
                driver = Hiroshi_Wada;
            }
            else if (!strcmp(formatString, "Hirotomo_Nakamura"))
            {
                driver = Hirotomo_Nakamura;
            }
            else if (!strcmp(formatString, "Hudson_Soft"))
            {
                driver = Hudson_Soft;
            }
            else if (!strcmp(formatString, "Imagitec_Design"))
            {
                driver = Imagitec_Design;
            }
            else if (!strcmp(formatString, "Imagineering"))
            {
                driver = Imagineering;
            }
            else if (!strcmp(formatString, "Irem"))
            {
                driver = Irem;
            }
            else if (!strcmp(formatString, "Jaleco"))
            {
                driver = Jaleco;
            }
            else if (!strcmp(formatString, "Jeroen_Tel"))
            {
                driver = Jeroen_Tel;
            }
            else if (!strcmp(formatString, "Junichi_Saito"))
            {
                driver = Junichi_Saito;
            }
            else if (!strcmp(formatString, "Karma_Studios"))
            {
                driver = Karma_Studios;
            }
            else if (!strcmp(formatString, "KCE_Japan"))
            {
                driver = KCE_Japan;
            }
            else if (!strcmp(formatString, "KCE_Kobe"))
            {
                driver = KCE_Kobe;
            }
            else if (!strcmp(formatString, "KCE_Osaka"))
            {
                driver = KCE_Osaka;
            }
            else if (!strcmp(formatString, "Kemco"))
            {
                driver = Kemco;
            }
            else if (!strcmp(formatString, "Konami"))
            {
                driver = Konami;
            }
            else if (!strcmp(formatString, "Kouji_Murata"))
            {
                driver = Kouji_Murata;
            }
            else if (!strcmp(formatString, "Kozue_Ishikawa"))
            {
                driver = Kozue_Ishikawa;
            }
            else if (!strcmp(formatString, "Kyouhei_Sada"))
            {
                driver = Kyouhei_Sada;
            }
            else if (!strcmp(formatString, "Lemon_Player"))
            {
                driver = Lemon_Player;
            }
            else if (!strcmp(formatString, "Lucky_Chicken"))
            {
                driver = Lucky_Chicken;
            }
            else if (!strcmp(formatString, "Lufia"))
            {
                driver = Lufia;
            }
            else if (!strcmp(formatString, "Make_Software"))
            {
                driver = Make_Software;
            }
            else if (!strcmp(formatString, "Marble_Madness"))
            {
                driver = Marble_Madness;
            }
            else if (!strcmp(formatString, "Mark_Cooksey"))
            {
                driver = Mark_Cooksey;
            }
            else if (!strcmp(formatString, "Martin_Walker"))
            {
                driver = Martin_Walker;
            }
            else if (!strcmp(formatString, "MIDI"))
            {
                driver = MIDI;
            }
            else if (!strcmp(formatString, "MMSS"))
            {
                driver = MMSS;
            }
            else if (!strcmp(formatString, "MPlay"))
            {
                driver = MPlay;
            }
            else if (!strcmp(formatString, "MusicBox"))
            {
                driver = MusicBox;
            }
            else if (!strcmp(formatString, "MusyX"))
            {
                driver = MusyX;
            }
            else if (!strcmp(formatString, "Namco"))
            {
                driver = Namco;
            }
            else if (!strcmp(formatString, "Natsume"))
            {
                driver = Natsume;
            }
            else if (!strcmp(formatString, "Neil_Baldwin"))
            {
                driver = Neil_Baldwin;
            }
            else if (!strcmp(formatString, "Nick_Eastridge"))
            {
                driver = Nick_Eastridge;
            }
            else if (!strcmp(formatString, "Nintendo_ST"))
            {
                driver = Nintendo_ST;
            }
            else if (!strcmp(formatString, "NMK"))
            {
                driver = NMK;
            }
            else if (!strcmp(formatString, "Nova"))
            {
                driver = Nova;
            }
            else if (!strcmp(formatString, "Now_Production"))
            {
                driver = Now_Production;
            }
            else if (!strcmp(formatString, "Ocean"))
            {
                driver = Ocean;
            }
            else if (!strcmp(formatString, "Pandora_Box"))
            {
                driver = Pandora_Box;
            }
            else if (!strcmp(formatString, "Paragon_5"))
            {
                driver = Paragon_5;
            }
            else if (!strcmp(formatString, "PCM"))
            {
                driver = PCM;
            }
            else if (!strcmp(formatString, "PCM_AudioArts"))
            {
                driver = PCM_AudioArts;
            }
            else if (!strcmp(formatString, "PCM_Eastridge"))
            {
                driver = PCM_Eastridge;
            }
            else if (!strcmp(formatString, "PCM_GHX"))
            {
                driver = PCM_GHX;
            }
            else if (!strcmp(formatString, "PCM_Klax"))
            {
                driver = PCM_Klax;
            }
            else if (!strcmp(formatString, "PCM_MK4"))
            {
                driver = PCM_MK4;
            }
            else if (!strcmp(formatString, "PCM_Vicarious3"))
            {
                driver = PCM_Vicarious3;
            }
            else if (!strcmp(formatString, "PCM_Vigilante_8"))
            {
                driver = PCM_Vigilante_8;
            }
            else if (!strcmp(formatString, "PCM_Zebco"))
            {
                driver = PCM_Zebco;
            }
            else if (!strcmp(formatString, "Pool_3D"))
            {
                driver = Pool_3D;
            }
            else if (!strcmp(formatString, "Probe_Software"))
            {
                driver = Probe_Software;
            }
            else if (!strcmp(formatString, "Puzzle_Challenge"))
            {
                driver = Puzzle_Challenge;
            }
            else if (!strcmp(formatString, "RARE"))
            {
                driver = RARE;
            }
            else if (!strcmp(formatString, "Reeb"))
            {
                driver = Reeb;
            }
            else if (!strcmp(formatString, "Saffire"))
            {
                driver = Saffire;
            }
            else if (!strcmp(formatString, "Sanrio_Carnival_2"))
            {
                driver = Sanrio_Carnival_2;
                }
            else if (!strcmp(formatString, "Sataru_Kurita"))
            {
                driver = Sataru_Kurita;
            }
            else if (!strcmp(formatString, "Sculptured_Software"))
            {
                driver = Sculptured_Software;
            }
            else if (!strcmp(formatString, "Sheep"))
            {
                driver = Sheep;
            }
			else if (!strcmp(formatString, "Smurfs_2"))
			{
				driver = Smurfs_2;
			}
            else if (!strcmp(formatString, "Software_Creations1"))
            {
                driver = Software_Creations1;
            }
            else if (!strcmp(formatString, "Software_Creations2"))
            {
                driver = Software_Creations2;
            }
            else if (!strcmp(formatString, "Source_1"))
            {
                driver = Source_1;
            }
            else if (!strcmp(formatString, "Source_2"))
            {
                driver = Source_2;
            }
            else if (!strcmp(formatString, "Square"))
            {
                driver = Square;
            }
            else if (!strcmp(formatString, "Studio_Cliche"))
            {
                driver = Studio_Cliche;
            }
            else if (!strcmp(formatString, "Sunsoft"))
            {
                driver = Sunsoft;
            }
            else if (!strcmp(formatString, "Taisuke_Araki"))
            {
                driver = Taisuke_Araki;
            }
            else if (!strcmp(formatString, "Taito"))
            {
                driver = Taito;
            }
            else if (!strcmp(formatString, "Taro_Bando"))
            {
                driver = Taro_Bando;
            }
            else if (!strcmp(formatString, "Tarantula_Studios"))
            {
                driver = Tarantula_Studios;
            }
            else if (!strcmp(formatString, "Technos_Japan"))
            {
                driver = Technos_Japan;
            }
            else if (!strcmp(formatString, "Tiertex"))
            {
                driver = Tiertex;
            }
            else if (!strcmp(formatString, "Titus_1"))
            {
                driver = Titus_1;
            }
            else if (!strcmp(formatString, "Titus_2"))
            {
                driver = Titus_2;
            }
            else if (!strcmp(formatString, "Toki_Tori"))
            {
                driver = Toki_Tori;
            }
            else if (!strcmp(formatString, "Torus_1"))
            {
                driver = Torus_1;
            }
            else if (!strcmp(formatString, "Torus_2"))
            {
                driver = Torus_2;
            }
            else if (!strcmp(formatString, "TOSE"))
            {
                driver = TOSE;
            }
            else if (!strcmp(formatString, "Ubi_Soft"))
            {
                driver = Ubi_Soft;
            }
            else if (!strcmp(formatString, "UGB_Player"))
            {
                driver = UGB_Player;
            }
            else if (!strcmp(formatString, "Visual_Impact"))
            {
                driver = Visual_Impact;
            }
            else if (!strcmp(formatString, "Wicked_Witch"))
            {
                driver = Wicked_Witch;
            }
            else if (!strcmp(formatString, "Winkysoft"))
            {
                driver = Winkysoft;
            }
            else if (!strcmp(formatString, "Wizard"))
            {
                driver = Wizard;
            }
            else if (!strcmp(formatString, "Xantera"))
            {
                driver = Xantera;
            }
            else
            {
                printf("ERROR: Invalid sound engine name!\n");
                exit(1);
            }

            /*Parse the parameters*/
            for (i = 0; i < 4; i++)
            {
                for (j = 0; j < 50; j++)
                {
                    parameters[i][j] = 0;
                }
            }

            i = 0;
            j = 0;
            z = 0;

            while (paramString[i] != 0)
            {
                if (paramString[i] != '\\')
                {
                    parameters[z][j] = paramString[i];
                    i++;
                    j++;
                }
                else if (paramString[i] == '\\')
                {
                    parameters[z][j] = 0;
                    i++;
                    j = 0;
                    z++;
                }
            }

            gb2MID(rom, banks, numBanks, driver, parameters);
            printf("The operation was successfully completed!\n");
            return 0;
        }
    }
}