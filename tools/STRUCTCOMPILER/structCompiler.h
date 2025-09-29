#ifndef STRUCTCOMPILER_H
#define STRUCTCOMPILER_H

#include <pthread.h>
#include <vector>
#include <stdio.h>
#include <string.h>
#include <string>

#define STRUCTC

/*      pre mods
 * unsigned
 */
#define SC_NONE     0x0000
#define SC_UNSIGNED 0x0001
#define SC_LISTOF   0x0002
#define SC_ARRAYOF  0x0004

/*      Types
 * char
 * char *       // dynamic sized string
 * char [size]      // fixed size string
 * pchar        // pascal
 * short
 * long
 */

enum {
   SC_CHAR  = 0,
   SC_RAW   = 1,
   SC_SHORT = 2,
   SC_LONG  = 3,
   SC_FLOAT = 4,
   SC_DOUBLE= 5,
   SC_SRAW  = 6,
   SC_STRUCT= 100
};

/*      post mods
 *
 */

struct dataType
{
    unsigned short optional;
    unsigned short premods;
    unsigned short star;
    unsigned short type;
    char typeName[250];
    unsigned short postmods;
    unsigned short size;
    char name[250];
};

struct dataStruct
{
    unsigned short externStruct;
    dataType* choice;
    std::vector<dataType*> dataTypes;
    char name[250];
    short isunion;
    short versionCheck;
    short optionalCount;
    bool is_cxx;
};

struct protocol
{
    std::vector<std::string> headers;
    std::vector<std::string> headInserts;
    std::vector<dataStruct*> stubs;
    std::vector<dataStruct*> dataStructs;
    char name[250];
};

int parseSource(protocol* p,FILE *outfile);
int writeHeader(protocol* p,FILE *outfile);
int writeHeadOfRoutine(protocol* p,FILE *outfile);
int writeDecodeRoutine(protocol* p,FILE *outfile);
int writeDecodeFileRoutine(protocol* p,FILE *outfile);
int writeEncodeRoutine(protocol* p,FILE *outfile);
int writeEncodeCSVRoutine(protocol* p,FILE *outfile);
int writeDecodeCSVRoutine(protocol* p,FILE *outfile);
int writeFreeRoutine(protocol* p,FILE *outfile);
int writePrintRoutine(protocol* p,FILE *outfile);
int writeCopyRoutine(protocol* p,FILE *outfile);
int writeCompareRoutine(protocol* p,FILE *outfile);
int writeStubsRoutine(protocol* p,FILE *outfile);

void writeGetList(FILE *outfile);
void writeCopyRoutines(FILE *outfile);
void writeEscapeRoutines(FILE *outfile);

void defineStructure(protocol* p,dataStruct* ds,FILE *outfile);

void decodeStructure(protocol* p,dataStruct* dat,FILE *outfile,char *base,int indent);
void decodeFileStructure(protocol* p,dataStruct* dat,FILE *outfile,char *base,int indent);
void encodeStructure(protocol* p,dataStruct* dat,FILE *outfile,char *base,int indent);
void printStructure(protocol* p,dataStruct* dat,FILE *outfile,char *base,int indent);

void optionalCheckEnd(dataType* dt,dataStruct* ds,int *indent,FILE *outfile);
void optionalCheckStart(const char *label,dataType* dt,dataStruct* ds,int *indent,FILE *outfile);
void optionalDecodeCheckEnd(dataType* dt,dataStruct* ds,int *indent,FILE *outfile);
void optionalDecodeCheckStart(const char *label,dataType* dt,dataStruct* ds,int *indent,FILE *outfile);

int lookupsymtable(const char *sym);

void scprint(unsigned long level, const char * format, ...);
int pre_fprintf(int tabcount,FILE *stream,const char *format,...);

#define MAX_TYPES 7
#define MAX_PREMODS 2

extern char typeStrs[MAX_TYPES][20];
extern char premodStrs[MAX_PREMODS][20];
extern protocol* gProt;
extern float gVersion;
extern float gVersionTmp;
extern int gStubs;
extern int gEncodeBinary;
extern int gEncodeCSV;
extern int gDecodeBinary;
extern int gDecodeCSV;
extern int gHeader;
extern int gNames;
extern int gPrint;
extern int gFree;
extern int gCopy;
extern int gCompare;
extern char *gHeaderName;
extern char *gStubName;
extern char *gName;

#endif

