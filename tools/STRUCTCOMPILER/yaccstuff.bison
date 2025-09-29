
%{

#include "structCompiler.h"
#include <assert.h>

#define YYERROR_VERBOSE

extern protocol* gProt;
dataStruct* gDSP;
dataType* gVar;

char gHeaderLabel[120]="";
char gStub[120]="";
float gVersionTmp=-1.0;
float gVersion=-1.0;

extern char yytext[];
extern int yylex(void);

extern void scprint(unsigned long level, const char * format, ...);

void yyerror(const char *s);
int findType(char *name);
int lookupsymtable(const char *name);
dataStruct* getsymtable(const char *name);

%}

%start mystartsymbol

%token  OPTIONAL ARRAY DATATYPE KEYWORD IDENTIFIER OPERATOR START_BLOCK END_BLOCK END_STATEMENT UNRECOGNISED_CHAR EXTERN STRUCT UNION STAR LISTOF ARRAYOF UNSIGNED INCLUDE VERSION HEADERNAME FLOAT VERSIONSTR LVERSIONSTR RVERSIONSTR CHECKVERSION STUBS HEADERIN

%%

mystartsymbol :		structlist						{
											scprint(2, "A wonderfully complete datafile \n");
											return 1;
										}

structlist :		structlist validsc
			| validsc

validsc :		structure
			| include
			| version
			| header
			| stubs

structure :		checkver datatypedec START_BLOCK declist END_BLOCK	{
											scprint(2, "we have a stucture\n");
											gDSP->versionCheck=1;
											gDSP=NULL;
										}
			| datatypedec START_BLOCK declist END_BLOCK		{
											scprint(2, "we have a stucture\n");
											gDSP->versionCheck=0;
											gDSP=NULL;
										}
			| EXTERN datatypedec					{
											scprint(2, "we have a EXTERN stucture\n");
											gDSP->externStruct=1;
											gDSP=NULL;
										}

version :		 VERSION vname						{
											gVersion=gVersionTmp;
										}

vname :			FLOAT							{
											gVersionTmp=atof(yytext);
											scprint(2, "float [%f]\n",gVersionTmp);
										}
			| VERSIONSTR						{
											sscanf(yytext,"$Rev: %f",&gVersionTmp);
											scprint(1, "version str[%f]\n",gVersionTmp);
										}
			| LVERSIONSTR						{
											sscanf(yytext,"$LastChangedRevision: %f",&gVersionTmp);
											scprint(1, "version str[%f]\n",gVersionTmp);
										}
			| RVERSIONSTR						{
											sscanf(yytext,"$Revision: %f",&gVersionTmp);
											scprint(1, "version str[%f]\n",gVersionTmp);
										}

include :		 INCLUDE hname
										{
											gProt->headers.emplace_back(gHeaderLabel);
											*gHeaderLabel='0';
										}

hname :			HEADERNAME						{
											strcpy(gHeaderLabel,yytext);
										}

stubs :		 STUBS IDENTIFIER
										{
											scprint(2, "start stub yytext=[%s]",yytext);
											gDSP = new dataStruct();
											strcpy(gDSP->name,yytext);
											gDSP->isunion=0;
											gDSP->versionCheck=0;
											scprint(2, "we have a Stub stucture\n");
											gDSP->externStruct=1;
											gProt->dataStructs.push_back(gDSP);
											gProt->stubs.push_back(gDSP);
											gDSP=NULL;
										}

header :	 HEADERIN
										{
											/* HACKER */
											char *x=yytext +strlen("header ");
											scprint(2, "We have headerline[%s]\n",x);
											gProt->headInserts.emplace_back(x);
										}


datatypedec :		structdec
			| uniondec

structdec :		STRUCT IDENTIFIER					{
											scprint(1, "start struct yytext=[%s]\n",yytext);
											gDSP = getsymtable(yytext);

											if(gDSP==NULL) gDSP = new dataStruct();
											strcpy(gDSP->name,yytext);
											gDSP->isunion=0;
											gDSP->versionCheck=0;
											gProt->dataStructs.push_back(gDSP);
										}


uniondec :		 UNION IDENTIFIER					{
											scprint(1, "start union yytext=[%s]",yytext);
											gDSP = new dataStruct();
											strcpy(gDSP->name,yytext);
											gDSP->isunion=1;
											gDSP->versionCheck=0;
											gDSP->optionalCount=0;
											gVar = new dataType();
											gVar->type=SC_SHORT;
											strcpy(gVar->name,"choice");
											gDSP->choice = gVar;
											gVar=NULL;
											gProt->dataStructs.push_back(gDSP);
										}

declist :		declist declaration
			| declaration

declaration :		decstart endstatement					{
											scprint(2, "Declaration.\n");
											gDSP->dataTypes.push_back(gVar);
											gVar=NULL;
										}
			| decstart array endstatement				{
											scprint(2, "Declaration\n");
											gDSP->dataTypes.push_back(gVar);
											gVar=NULL;
										}

endstatement :		END_STATEMENT						{
											scprint(2, "End statement\n");
										}
			| optional END_STATEMENT				{
											scprint(2, "End statement\n");
										}


array :			ARRAY							{
											scprint(2, "we have a array bit[%s][%d]\n",yytext,atol(&yytext[1]));
											gVar->size=atol(&yytext[1]);
										}

star :			STAR							{
											scprint(2, "we have a star [%s]\n",yytext);
											gVar->star=1;
										}

optional :		OPTIONAL						{
											scprint(2, "we have a optional [%s]\n",yytext);
											gVar->optional=1;
											gDSP->optionalCount++;
										}

decstart :		datatype IDENTIFIER					{
											scprint(2, "got a var name[%s]\n",yytext);
											strcpy(gVar->name,yytext);
										}
			| datatype star IDENTIFIER				{
											scprint(2, "got a var name[%s]\n",yytext);
											strcpy(gVar->name,yytext);
										}

datatype :		DATATYPE						{
											scprint(2, "got a datatype [%s]\n",yytext);
											int type;

											if((type=findType(yytext))<0)
												yyerror("internal error");

											if(!gVar)
												gVar = new dataType();
											gVar->type=type;

											if(type==SC_STRUCT)
												strcpy(gVar->typeName,yytext);
										}
			| listof DATATYPE					{
											scprint(2, "got a datatype [%s]\n",yytext);
											int type;

											if((type=findType(yytext))<0)
												yyerror("internal error");

											if(!gVar)
												gVar = new dataType();
											gVar->type=type;
											gVar->premods|=SC_LISTOF;

											if(type==SC_STRUCT)
												strcpy(gVar->typeName,yytext);
										}
			| arrayof DATATYPE					{
											scprint(2, "got a datatype [%s]\n",yytext);
											int type;

											if((type=findType(yytext))<0)
												yyerror("internal error");

											if(!gVar)
												gVar = new dataType();
											gVar->type=type;
											gVar->premods|=SC_ARRAYOF;

											if(type==SC_STRUCT)
												strcpy(gVar->typeName,yytext);
										}
			| unsigned DATATYPE					{
											scprint(2, "got a unsigned datatype [%s]\n",yytext);
											int type = findType(yytext);

											switch(type)
											{
												case SC_CHAR:
												case SC_SHORT:
												case SC_LONG:
													if(!gVar)
														gVar = new dataType();
													gVar->type=type;
													gVar->premods|=SC_UNSIGNED;
												break;
												default:
													yyerror("can't have \"unsigned\" of this type");
												break;
											}
										}

listof :		LISTOF							{
											scprint(2, "got a listof\n");
										}

unsigned :		UNSIGNED						{
											scprint(2, "got unsigned\n");
										}

arrayof :		ARRAYOF							{
											scprint(2, "got an arrayof\n");
										}

checkver :		CHECKVERSION						{
											scprint(2, "got an checkversion\n");
										}
%%
/* start of programs */

void yyerror(const char *s)
{
	fprintf(stderr,"%s\n",s);
	exit(1);
}
int findType(char *name)
{
	for(int i=0;i<MAX_TYPES;i++) {
		scprint(2, "here with %d as i [%s]\n",i,typeStrs[i]);
		if(strcmp(typeStrs[i],name)==0)
			return i;
	}

	if (lookupsymtable(name))
	   return SC_STRUCT;

	return -1;
}

dataStruct* getsymtable(const char *name)
{
	if(!gProt) return 0;
	for (auto d : gProt->dataStructs) {
	    if (strcmp(name, d->name) == 0) return d;
	}
	return nullptr;
}

int lookupsymtable(const char *name)
{
	return (getsymtable(name) != nullptr);
}

bool isDataType(const char* name)
{
	dataStruct* dtp=getsymtable(name);
	return dtp != nullptr;
}
