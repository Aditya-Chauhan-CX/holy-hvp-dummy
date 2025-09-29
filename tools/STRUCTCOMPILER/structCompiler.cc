#define _MAIN_
#define MAINLINE
#include "structCompiler.h"
#include <sys/errno.h>
#include <stdarg.h>
#include <ctype.h>

int yyparse(void);
extern FILE *yyin;
extern float gVersion;
static int parseCommandLine(int argc,char *argv[]);
static void usage(char *pname);
int glob_logDebugLevel = 0;
#define VALIDSTR(x) (x && x[0])

char errorStr[1024]="none";
protocol* gProt;

char premodStrs[MAX_PREMODS][20]=
{
    "",
    "unsigned"
};
char typeStrs[MAX_TYPES][20]=
{
    "char",
    "raw",
    "short",
    "long",
    "float",
    "double",
    "sraw"
};

int gStubs=0;
int gEncodeBinary=0;
int gEncodeCSV=0;
int gDecodeBinary=0;
int gDecodeCSV=0;
int gHeader=0;
int gNames=0;
int gPrint=0;
int gFree=0;
int gCopy=0;
int gCompare=0;
char *gHeaderName=NULL;
char *gStubName=NULL;
std::vector<FILE*> gFiles;
char *gName=NULL;


int main (int argc, char **argv)
{
    FILE *outfile=nullptr,*infile=nullptr;
    char tname[512];
    protocol prot={};
    int index=1;

    gProt = &prot;

    if(!parseCommandLine(argc,argv))
    {
        usage(argv[0]);
        exit(1);
    }

    char *p = (gName) ? strrchr(gName,'.') : nullptr;

    // Open source file
    if((infile=fopen(gName,"r"))==nullptr)
    {
        fprintf(stderr, "error opening source file %s: %s\n",argv[1],strerror(errno));
        exit(1);
    }

    if(p) *p='\0'; // make the extension go away

    // parse source file
    if(parseSource(&prot,infile)==0)
    {
        fprintf(stderr, "error parseing source file %s: %s\n",argv[1],errorStr);
        exit(1);
    }

    fclose(infile);



    if(gStubs && prot.stubs.size() > 0)
    {
        if(!gStubName)
        {
            sprintf(tname,"%s_stubs.cc",prot.name);
            gStubName=strdup(tname);
        }

        // Open header file for output
        if((outfile=fopen(gStubName,"w"))==nullptr)
        {
            fprintf(stderr, "error opening stubs file %s: %s\n",gStubName,strerror(errno));
            exit(1);
        }

        // Write Stubs routine
        if(writeStubsRoutine(&prot,outfile)==0)
        {
            fprintf(stderr, "Error writing copy routine %s: %s\n",gStubName,errorStr);
            exit(1);
        }
        fclose(outfile);
    }

    if(gHeader)
    {
        if(!gHeaderName)
        {
            sprintf(tname,"%s.h",prot.name);
            gHeaderName=strdup(tname);
        }

        // Open header file for output
        if((outfile=fopen(gHeaderName,"w"))==nullptr)
        {
            fprintf(stderr, "error opening header file %s: %s\n",tname,strerror(errno));
            exit(1);
        }

        // Create Header file
        if(writeHeader(&prot,outfile)==0)
        {
            fprintf(stderr, "Error writing header %s: %s\n",tname,errorStr);
            exit(1);
        }
        fclose(outfile);
    }

    if(gFiles.size()==0)
    {
        sprintf(tname,"%s.cc",prot.name);

        // Open routines file for output
        if((outfile=fopen(tname,"w"))==nullptr)
        {
            fprintf(stderr, "error opening C file %s: %s\n",tname,strerror(errno));
            exit(1);
        }
        gFiles.push_back(outfile);
    }

    for (auto outfile : gFiles) {
        // Write head of routine file
        if(writeHeadOfRoutine(&prot,outfile)==0)
        {
            fprintf(stderr, "Error writing head of routine %s\n",errorStr);
            exit(1);
        }

        // Write Encoder routine
        if((gEncodeBinary==index) && (writeEncodeRoutine(&prot,outfile)==0))
        {
            fprintf(stderr, "Error writing encode routine %s\n",errorStr);
            exit(1);
        }

        // Write decoder routine
        if((gDecodeBinary==index) && (writeDecodeRoutine(&prot,outfile)==0))
        {
            fprintf(stderr, "Error writing decode routine %s\n",errorStr);
            exit(1);
        }

        // Write CSVEncoder routine
        if((gEncodeCSV==index) && (writeEncodeCSVRoutine(&prot,outfile)==0))
        {
            fprintf(stderr, "Error writing encode routine %s\n",errorStr);
            exit(1);
        }

        // Write CSVDecoder routine
        if((gDecodeCSV==index) && (writeDecodeCSVRoutine(&prot,outfile)==0))
        {
            fprintf(stderr, "Error writing encode routine %s\n",errorStr);
            exit(1);
        }

        // Write Free routine
        if((gFree==index) && (writeFreeRoutine(&prot,outfile)==0))
        {
            fprintf(stderr, "Error writing free routine %s\n",errorStr);
            exit(1);
        }

        // Write Print routine
        if((gPrint==index) && (writePrintRoutine(&prot,outfile)==0))
        {
            fprintf(stderr, "Error writing print routine %s\n",errorStr);
            exit(1);
        }

        // Write copy routine
        if((gCopy==index) && (writeCopyRoutine(&prot,outfile)==0))
        {
            fprintf(stderr, "Error writing copy routine %s\n",errorStr);
            exit(1);
        }

        // Write Compare outfile
        if((gCompare==index) && (writeCompareRoutine(&prot,outfile)==0))
        {
            fprintf(stderr, "Error writing compare routine %s\n",errorStr);
            exit(1);
        }

        fclose(outfile);
        index++;
    }
}

static void usage(char *pname)
{
    fprintf(stderr,"\n\nUsage: %s -[d[0-10]]V[i <input file name>][s <stubs file name>][h <header file name>][o <outputile>][m[se[bc]d[bc]hpfcCo]] \n\n\n",pname);
    fprintf(stderr,"\td[0-10]                                      : debug level. Default value is 0\n");
    fprintf(stderr,"\tV                                            : Version string\n");
    fprintf(stderr,"\ti                                            : input file name (.s)\n");
    fprintf(stderr,"\ts                                            : Stubs file name\n");
    fprintf(stderr,"\th                                            : Header file name\n");
    fprintf(stderr,"\to                                            : Output file name that subsequent mask arguments get written to.\n");
    fprintf(stderr,"\tm[se[bc]d[bc]hpfcCo]                         : Mask for routine creation.\n");
    fprintf(stderr,"\t       s                                     : Create Stubs routines.\n");
    fprintf(stderr,"\t       e[bc]                                 : Create encode routines.\n");
    fprintf(stderr,"\t               b                             : Create encode binary routines.\n");
    fprintf(stderr,"\t               c                             : Create encode CSV routines.\n");
    fprintf(stderr,"\t       d[bc]                                 : Create decode routines.\n");
    fprintf(stderr,"\t               b                             : Create decode binary routines.\n");
    fprintf(stderr,"\t               c                             : Create decode CSV routines.\n");
    fprintf(stderr,"\t       h                                     : Create header routines.\n");
    fprintf(stderr,"\t       p                                     : Create print routines.\n");
    fprintf(stderr,"\t       f                                     : Create free routines.\n");
    fprintf(stderr,"\t       c                                     : Create copy routines.\n");
    fprintf(stderr,"\t       C                                     : Create Compare routines.\n");
}

static int parseCommandLine(int argc,char *argv[])
{
   int retval=true;

    int nomask=gHeader=gEncodeBinary=gDecodeBinary=gPrint=gFree=gCopy=gCompare=1;

   if(argc <= 1)
      retval=false;
   else if(argc == 2 && *argv[1]!='-')
        gName=strdup(argv[1]);
    else
   {
      for(int i=1; i < argc && retval; i++)
      {
         switch(argv[i][0])
         {
         case '-':
            switch(argv[i][1])
            {
            case 'V': // Version
               printf("%s\n",HOLLY_BUILD_IDENTIFIER);
               exit(0);
               break;
            case 'd': // DEBUGGING
               if((i+1) < argc && argv[i+1][0]!='-')
               {
                  if(sscanf(argv[++i],"%d",&glob_logDebugLevel)!=1)
                     retval=false;
               }
               else
                  retval=false;
               break;
            case 'h': //outputfile
               if((i+1) < argc && argv[i+1][0]!='-')
                  gHeaderName=strdup(argv[++i]);
               else
                  retval=false;
               break;
            case 's': //outputfile
               if((i+1) < argc && argv[i+1][0]!='-')
                  gStubName=strdup(argv[++i]);
               else
                  retval=false;
               break;
            case 'o': //outputfile
               if((i+1) < argc && argv[i+1][0]!='-')
               {
                  FILE *outfile;
                  if((outfile=fopen(argv[++i],"w"))==nullptr)
                  {
                     fprintf(stderr, "error opening C file %s: %s\n",argv[i],strerror(errno));
                     exit(1);
                  }
                  gFiles.emplace_back(outfile);
               }
               else
                  retval=false;
               break;
            case 'i': //Import

               if((i+1) < argc && argv[i+1][0]!='-')
                  gName=strdup(argv[++i]);
               else
                  retval=false;
               break;
            case 'm': // SET
            {
               if(nomask) nomask=gHeader=gEncodeBinary=gDecodeBinary=gPrint=gFree=gCopy=gCompare=0;
               char *mask=&argv[i][2];

               while(*mask)
               {
                  switch(*mask)
                  {
                  case 's': //stubs
                     gStubs=999;
                     break;
                  case 'e': //encode
                     switch(*++mask)
                     {
                     case 'b':
                        gEncodeBinary=gFiles.size() + 1;
                        break;
                     case 'c':
                        gEncodeCSV=gFiles.size() + 1;
                        break;
                     default:
                        fprintf(stderr,"Unknown switch[%c]",*mask);
                        retval=false;
                        break;
                     }
                     break;
                  case 'd': //decode
                     switch(*++mask)
                     {
                     case 'b':
                        gDecodeBinary=gFiles.size() + 1;
                        break;
                     case 'c':
                        gDecodeCSV=gFiles.size() + 1;
                        break;
                     default:
                        fprintf(stderr,"Unknown switch[%c]",*mask);
                        retval=false;
                        break;
                     }
                     break;
                  case 'n': //print
                     gNames=gFiles.size() + 1;
                     break;
                  case 'h': //print
                     gHeader=999;
                     break;
                  case 'p': //print
                     gPrint=gFiles.size() + 1;
                     break;
                  case 'f': //free
                     gFree=gFiles.size() + 1;
                     break;
                  case 'c': //copy
                     gCopy=gFiles.size() + 1;
                     break;
                  case 'C': //forced stringList
                     gCompare=gFiles.size() + 1;
                     break;
                  default:
                     fprintf(stderr,"Unknown switch[%c]",*mask);
                     retval=false;
                     break;
                  }
                  mask++;
               }
            }
            break;
            default:
               retval=false;
               break;
            }
            break;
         default:
            retval=false;
            break;
         }
      }
   }

    if(retval && !(VALIDSTR(gName) && (gStubs || gEncodeBinary || gEncodeCSV || gDecodeBinary || gDecodeCSV || gHeader || gPrint || gFree || gCopy || gCompare || gNames)))
        retval=0;

   return retval;
}

int parseSource(protocol* p,FILE *infile)
{
    int retval=true;
    char *ptr;
    yyin=infile;
    yyparse();
    strcpy(p->name,(ptr=strrchr(gName,'/'))? ptr+1 : gName);
    if((ptr=strrchr(p->name,'.')))
        *ptr='\0';

    return retval;
}

int writeHeadOfRoutine(protocol* p,FILE *outfile)
{
    int retval=true;
    fprintf(outfile,"#include \"%s.h\"\n\n",p->name);

    if(gVersion > 0.0)
    {
        fprintf(outfile,"\nfloat gSCVersion_%s=%f;\n",gName,gVersion);
        fprintf(outfile,"float gSCVersionTmp_%s=%f;\n\n",gName,gVersion);

        fprintf(outfile,"float getVersion_%s(void)\n",gName);
        fprintf(outfile,"{\n");
        fprintf(outfile,"\treturn gSCVersion_%s;",gName);
        fprintf(outfile,"}\n\n");

        fprintf(outfile,"void ignoreVersion_%s()\n",gName);
        fprintf(outfile,"{\n");
        fprintf(outfile,"\tgSCVersionTmp_%s=-1;",gName);
        fprintf(outfile,"}\n\n");

        fprintf(outfile,"void activateVersion_%s()\n",gName);
        fprintf(outfile,"{\n");
        fprintf(outfile,"\tgSCVersionTmp_%s=gSCVersion_%s;",gName,gName);
        fprintf(outfile,"}\n\n");
    }
    return retval;
}

void writeEscapeRoutines(FILE *outfile)
{
    fprintf(outfile,"int escape_strchar(char *dst,char source)\n");
    fprintf(outfile,"{\n");
    fprintf(outfile,"\tint count=0;\n");
    fprintf(outfile,"\tswitch(source)\n");
    fprintf(outfile,"\t{\n");
    fprintf(outfile,"\t\tcase '\\n':\n");
    fprintf(outfile,"\t\t\t*dst++='\\\\';\n");
    fprintf(outfile,"\t\t\t*dst++='n';\n");
    fprintf(outfile,"\t\t\tcount=2;\n");
    fprintf(outfile,"\t\tbreak;\n");
    fprintf(outfile,"\t\tcase '\\r':\n");
    fprintf(outfile,"\t\t\t*dst++='\\\\';\n");
    fprintf(outfile,"\t\t\t*dst++='r';\n");
    fprintf(outfile,"\t\t\tcount=2;\n");
    fprintf(outfile,"\t\tbreak;\n");
    fprintf(outfile,"\t\tcase '\\t':\n");
    fprintf(outfile,"\t\t\t*dst++='\\\\';\n");
    fprintf(outfile,"\t\t\t*dst++='t';\n");
    fprintf(outfile,"\t\t\tcount=2;\n");
    fprintf(outfile,"\t\tbreak;\n");
    fprintf(outfile,"\t\tcase '\\\\': case ',': case '{': case '}':\n");
    fprintf(outfile,"\t\t\t*dst++='\\\\';\n");
    fprintf(outfile,"\t\t\tcount++;\n");
    fprintf(outfile,"\t\tdefault:\n");
    fprintf(outfile,"\t\t\t*dst++=source;\n");
    fprintf(outfile,"\t\t\tcount++;\n");
    fprintf(outfile,"\t\tbreak;\n");
    fprintf(outfile,"\t}\n");
    fprintf(outfile,"\treturn count;\n");
    fprintf(outfile,"}\n");
    fprintf(outfile,"int escape_strcpy(char *dst,char *source)\n");
    fprintf(outfile,"{\n");
    fprintf(outfile,"\tint count=0,icount=0;\n");
    fprintf(outfile,"\t*dst='\\0';\n");
    fprintf(outfile,"\twhile(*source)\n");
    fprintf(outfile,"\t{\n");
    fprintf(outfile,"\t\ticount=escape_strchar(dst,*source);\n");
    fprintf(outfile,"\t\tcount+=icount;\n");
    fprintf(outfile,"\t\tdst+=icount;\n");
    fprintf(outfile,"\t\tsource++;\n");
    fprintf(outfile,"\t}\n");
    fprintf(outfile,"\n");
    fprintf(outfile,"\treturn count;\n");
    fprintf(outfile,"}\n");
}
void writeGetList(FILE *outfile)
{
    fprintf(outfile,"static int scGetListItem(unsigned char *source,char *dest)\n");
    fprintf(outfile,"{\n");
    fprintf(outfile,"\tunsigned char *start=source,*sstart;\n");
    fprintf(outfile,"\tint bcount=0,done=0,rears=0;\n");
    fprintf(outfile,"\n");
    fprintf(outfile,"\tsstart=source;\n");
    fprintf(outfile,"\n");
    fprintf(outfile,"\twhile(*source && !done)\n");
    fprintf(outfile,"\t{\n");
    fprintf(outfile,"\t\tswitch(*source)\n");
    fprintf(outfile,"\t\t{\n");
    fprintf(outfile,"\t\t\tcase '\"':\n");
    fprintf(outfile,"\t\t\t\tif(rears==0)\n");
    fprintf(outfile,"\t\t\t\t{\n");
    fprintf(outfile,"\t\t\t\t\trears=1;\n");
    fprintf(outfile,"\t\t\t\t\tif(sstart==source)\n");
    fprintf(outfile,"\t\t\t\t\t\tsource++;\n");
    fprintf(outfile,"\t\t\t\t\telse\n");
    fprintf(outfile,"\t\t\t\t\t\t*dest++=*source++;\n");
    fprintf(outfile,"\t\t\t\t}\n");
    fprintf(outfile,"\t\t\t\telse\n");
    fprintf(outfile,"\t\t\t\t{\n");
    fprintf(outfile,"\t\t\t\t\trears=0;\n");
    fprintf(outfile,"\t\t\t\t\tif(--bcount <= 0)\n");
    fprintf(outfile,"\t\t\t\t\t{\n");
    fprintf(outfile,"\t\t\t\t\t\tdone=1;\n");
    fprintf(outfile,"\t\t\t\t\t\twhile(*source &&(*source!=',' && *source != '\\n'))\n");
    fprintf(outfile,"\t\t\t\t\t\t\tsource++;\n");
    fprintf(outfile,"\t\t\t\t\tif(*source==',')\n");
    fprintf(outfile,"\t\t\t\t\t\t\tsource++;\n");
    fprintf(outfile,"\t\t\t\t\t}\n");
    fprintf(outfile,"\t\t\t\t\telse\n");
    fprintf(outfile,"\t\t\t\t\t\t*dest++=*source++;\n");
    fprintf(outfile,"\t\t\t\t}\n");
    fprintf(outfile,"\t\t\tbreak;\n");
    fprintf(outfile,"\t\t\tcase '{':\n");
    fprintf(outfile,"\t\t\t\t++bcount;\n");
    fprintf(outfile,"\t\t\t\tif(sstart==source)\n");
    fprintf(outfile,"\t\t\t\t\tsource++;\n");
    fprintf(outfile,"\t\t\t\telse\n");
    fprintf(outfile,"\t\t\t\t\t*dest++=*source++;\n");
    fprintf(outfile,"\t\t\tbreak;\n");
    fprintf(outfile,"\t\t\tcase '}':\n");
    fprintf(outfile,"\t\t\t\tif(--bcount <= 0)\n");
    fprintf(outfile,"\t\t\t\t{\n");
    fprintf(outfile,"\t\t\t\t\tdone=1;\n");
    fprintf(outfile,"\t\t\t\t\twhile(*source &&(*source!=',' && *source != '\\n'))\n");
    fprintf(outfile,"\t\t\t\t\t\tsource++;\n");
    fprintf(outfile,"\t\t\t\t\tif(*source==',')\n");
    fprintf(outfile,"\t\t\t\t\t\tsource++;\n");
    fprintf(outfile,"\t\t\t\t}\n");
    fprintf(outfile,"\t\t\t\telse\n");
    fprintf(outfile,"\t\t\t\t*dest++=*source++;\n");
    fprintf(outfile,"\t\t\tbreak;\n");
    fprintf(outfile,"\t\t\tcase '\\\\':\n");
    fprintf(outfile,"\t\t\t\tif(1)//if(bcount == 0 && rears==0)\n");
    fprintf(outfile,"\t\t\t\t{\n");
    fprintf(outfile,"\t\t\t\t\tif(*++source=='\\0') return PARSE_ERROR;\n");
    fprintf(outfile,"\t\t\t\t\tswitch(*source)\n");
    fprintf(outfile,"\t\t\t\t\t{\n");
    fprintf(outfile,"\t\t\t\t\t\tcase 'r':\n");
    fprintf(outfile,"\t\t\t\t\t\t\t*dest++='\\r';\n");
    fprintf(outfile,"\t\t\t\t\t\t\tsource++;\n");
    fprintf(outfile,"\t\t\t\t\t\tbreak;\n");
    fprintf(outfile,"\t\t\t\t\t\tcase 'n':\n");
    fprintf(outfile,"\t\t\t\t\t\t\t*dest++='\\n';\n");
    fprintf(outfile,"\t\t\t\t\t\t\tsource++;\n");
    fprintf(outfile,"\t\t\t\t\t\tbreak;\n");
    fprintf(outfile,"\t\t\t\t\t\tcase 't':\n");
    fprintf(outfile,"\t\t\t\t\t\t\t*dest++='\\t';\n");
    fprintf(outfile,"\t\t\t\t\t\t\tsource++;\n");
    fprintf(outfile,"\t\t\t\t\t\tbreak;\n");
    fprintf(outfile,"\t\t\t\t\t\tcase '\\\\':\n");
    fprintf(outfile,"\t\t\t\t\t\t\t*dest++='\\\\';\n");
    fprintf(outfile,"\t\t\t\t\t\t\tsource++;\n");
    fprintf(outfile,"\t\t\t\t\t\tbreak;\n");
    fprintf(outfile,"\t\t\t\t\t\tdefault:\n");
    fprintf(outfile,"\t\t\t\t\t\t\t*dest++=*source++;\n");
    fprintf(outfile,"\t\t\t\t\t\tbreak;\n");
    fprintf(outfile,"\t\t\t\t\t}\n");
    fprintf(outfile,"\t\t\t\t}\n");
    fprintf(outfile,"\t\t\t\telse\n");
    fprintf(outfile,"\t\t\t\t\t*dest++=*source++;\n");
    fprintf(outfile,"\t\t\tbreak;\n");
    fprintf(outfile,"\t\t\tcase ',':\n");
    fprintf(outfile,"\t\t\t\tif(bcount == 0 && rears==0)\n");
    fprintf(outfile,"\t\t\t\t{\n");
    fprintf(outfile,"\t\t\t\t\tdone=1;\n");
    fprintf(outfile,"\t\t\t\t\tsource++;\n");
    fprintf(outfile,"\t\t\t\t}\n");
    fprintf(outfile,"\t\t\t\telse\n");
    fprintf(outfile,"\t\t\t\t\t*dest++=*source++;\n");
    fprintf(outfile,"\t\t\tbreak;\n");
    fprintf(outfile,"\t\t\tdefault:\n");
    fprintf(outfile,"\t\t\t\t*dest++=*source++;\n");
    fprintf(outfile,"\t\t\tbreak;\n");
    fprintf(outfile,"\t\t}\n");
    fprintf(outfile,"\t}\n");
    fprintf(outfile,"\n");
    fprintf(outfile,"\t*dest--='\\0';\n");
//  fprintf(outfile,"\twhile((dest > dstart) && isspace(*dest) && (*(dest-1)!='\\\\'))\n");
//  fprintf(outfile,"\t\t*dest--='\\0';\n");
    fprintf(outfile,"\t\n");
//  fprintf(outfile,"\tprintf(\"dstart=[%%s]\\n\",dstart);\n");
    fprintf(outfile,"\treturn source-start;\n");
    fprintf(outfile,"}\n");
}
void optionalCheckEnd(dataType* dt,dataStruct* ds,int *indent,FILE *outfile)
{
    if(dt->optional)
    {
        (*indent)--;
        pre_fprintf(*indent,outfile,"}\n");
    }
}
void upcase(char* s)
{
for (;*s;++s) { *s = toupper(*s); }
}
void optionalCheckStart(const char *label,dataType* dt,dataStruct* ds,int *indent,FILE *outfile)
{
    char buffer[1024];

    if(dt->optional)
    {
        sprintf(buffer,"%s_%s_PRESENT",dt->name,ds->name);
        upcase(buffer);
        pre_fprintf(*indent,outfile,"if(SC_ISPRESENT(%s,%s))\n\t{\n",label,buffer);
        (*indent)++;
    }
}
void scprint(unsigned long level, const char * format, ...)
{
    va_list args;

    if (glob_logDebugLevel >= level)
    {
        va_start(args, format);
        vprintf(format, args);
        va_end(args);
    }
}



int pre_fprintf(int tabcount,FILE *stream,const char *format,...)
{
    va_list arglist;
    int i,n=0;

    for (i=0;i<tabcount;i++)
        n += fprintf(stream,"  ");

    va_start(arglist,format);
    n += vfprintf(stream,format,arglist);
    va_end(arglist);

    return n;
}
