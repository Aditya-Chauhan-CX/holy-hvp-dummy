#include "structCompiler.h"

static int count=-1;

void decodeCSVType(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void decodeCSVStruct(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void decodeCSVLong(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void decodeCSVShort(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void decodeCSVRaw(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void decodeCSVSraw(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void decodeCSVChar(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void decodeCSVListOf(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void decodeCSVArrayOf(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void decodeCSVFloat(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void decodeCSVDouble(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void decodeCSVStructure(protocol* p,dataStruct* ds,FILE *outfile,char *base,int indent);

void optionalDecodeCheckEnd(dataType* dt,dataStruct* ds,int *indent,FILE *outfile)
{
    if(dt->optional)
    {
        (*indent)--;
        pre_fprintf(*indent,outfile,"}\n\n");
    }
}
void optionalDecodeCheckStart(const char *label,dataType* dt,dataStruct* ds,int *indent,FILE *outfile)
{
    char buffer[1024];

    fprintf(outfile," { int tlen;\n");
    fprintf(outfile,"  if((tlen=scGetListItem(&data[index],tbuffer))<=0)\n");
    fprintf(outfile,"    return PARSE_ERROR;\n\n");
    fprintf(outfile,"  index+=tlen;\n\n");
    fprintf(outfile," }\n");

    if(dt->optional)
    {
        sprintf(buffer,"%s_%s_PRESENT",dt->name,ds->name);
        for (char* c = buffer; *c; ++c) { *c = toupper(*c); }
        pre_fprintf(*indent,outfile,"if(VALIDSTR(tbuffer))\n  {\n    SC_SETPRESENT(%s,%s);\n",label,buffer);
        (*indent)++;
    }
}
int writeDecodeCSVRoutine(protocol* p,FILE *outfile)
{
    int retval=true;
    char base[2048];

    writeGetList(outfile);
    for (auto ds : p->dataStructs)
    {
        if(ds->externStruct==0)
        {
            sprintf(base,"p->");

            fprintf(outfile,"int decodeCSV_%s_Message(%s *p,unsigned char *data) {\n"
                "  int index=0;\n",
                ds->name,ds->name);
            fprintf(outfile,"    char tbuffer[24576];\n");
            fprintf(outfile,"    tbuffer[0] = 0;\n");


            fprintf(outfile,"  if(!p ) return 0;\n\n");

            if(ds->versionCheck && gVersion > 0.0)
            {
                fprintf(outfile,"float tfloat=0.0;\n\n  if(gSCVersionTmp_%s > 0.0 && gSCVersion_%s > 0.0)\n  ",gName,gName);
                fprintf(outfile,"{    /* DecodeCSV Version Float */\n");

                fprintf(outfile,"    int tlen=scGetListItem(&data[index],tbuffer);\n");
                fprintf(outfile,"    index+=tlen;\n\n");
                fprintf(outfile,"    float tfloat;\n\n");
                fprintf(outfile,"    if((tlen <= 0) || (sscanf(tbuffer,\"%%f\",&tfloat)!=1) || (tfloat!=gSCVersion_%s))\n      return INCOMPATIBLE_VERSIONS;\n  }\n",gName);
            }

            decodeCSVStructure(p,ds,outfile,base,1);

            fprintf(outfile,"\nreturn index;\n}\n");
        }
    }
    return retval;
}

void decodeCSVStructure(protocol* p,dataStruct* ds,FILE *outfile,char *base,int indent)
{
    // Union processing
    if(ds->isunion)
    {
        int index=0;
        dataType* dt = ds->choice;
        decodeCSVType(p,dt,outfile,base,indent);

        pre_fprintf(indent,outfile,"switch(%s%s)\n",base,dt->name);
        pre_fprintf(indent,outfile,"{\n");
        indent++;
        strcat(base,"u.");

        for (auto dt : ds->dataTypes) {
            pre_fprintf(indent,outfile,"case %d:\n",index);
            pre_fprintf(indent,outfile,"{\n");
            indent++;
            scprint(2, "premod=%d star=%d type=%s postmod = %d size = %d name = %s\n",dt->premods,dt->star,dt->type==SC_STRUCT?dt->typeName:typeStrs[dt->type],dt->postmods,dt->size,dt->name);

            optionalDecodeCheckStart("p",dt,ds,&indent,outfile);

            if(dt->premods & SC_LISTOF)
                decodeCSVListOf(p,dt,outfile,base,indent);
            else if(dt->premods & SC_ARRAYOF)
                decodeCSVArrayOf(p,dt,outfile,base,indent);
            else
                decodeCSVType(p,dt,outfile,base,indent);

            optionalDecodeCheckEnd(dt,ds,&indent,outfile);

            indent--;
            pre_fprintf(indent,outfile,"}\n");
            pre_fprintf(indent,outfile,"break;\n");
            index++;
        }
        indent--;
        pre_fprintf(indent,outfile,"}\n");
    }
    else
    {
        pre_fprintf(indent,outfile,"/* DecodeCSV %s structure */\n",ds->name);
        for (auto dt : ds->dataTypes)
        {
            scprint(2, "premod=%d star=%d type=%s postmod = %d size = %d name = %s\n",dt->premods,dt->star,dt->type==SC_STRUCT?dt->typeName:typeStrs[dt->type],dt->postmods,dt->size,dt->name);

            optionalDecodeCheckStart("p",dt,ds,&indent,outfile);

            if(dt->premods & SC_LISTOF)
                decodeCSVListOf(p,dt,outfile,base,indent);
            else if(dt->premods & SC_ARRAYOF)
                decodeCSVArrayOf(p,dt,outfile,base,indent);
            else
                decodeCSVType(p,dt,outfile,base,indent);

            optionalDecodeCheckEnd(dt,ds,&indent,outfile);
        }
    }
}
void decodeCSVType(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
{
    switch(dt->type)
    {
        case SC_CHAR:
            decodeCSVChar(p,dt,outfile,base,indent);
        break;
        case SC_RAW:
            decodeCSVRaw(p,dt,outfile,base,indent);
        break;
        case SC_SRAW:
            decodeCSVSraw(p,dt,outfile,base,indent);
        break;
        case SC_SHORT:
            decodeCSVShort(p,dt,outfile,base,indent);
        break;
        case SC_LONG:
            decodeCSVLong(p,dt,outfile,base,indent);
        break;
        case SC_FLOAT:
            decodeCSVFloat(p,dt,outfile,base,indent);
        break;
        case SC_DOUBLE:
            decodeCSVDouble(p,dt,outfile,base,indent);
        break;
        case SC_STRUCT:
            decodeCSVStruct(p,dt,outfile,base,indent);
        break;
    }
}
void decodeCSVListOf(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
{
    dataType tdt;
    int sc=0;
    memcpy(&tdt,dt,sizeof(dataType));
    count++;
    // Get count of list
    pre_fprintf(indent++,outfile,"{\n");
    pre_fprintf(indent,outfile,"char tbuffer2[24576];\n");
    pre_fprintf(indent,outfile,"strcpy(tbuffer2,tbuffer);\n");
    pre_fprintf(indent,outfile,"unsigned char *q=(unsigned char *)tbuffer2;\n");
    //pre_fprintf(indent,outfile,"if(*q!='{')\n");
    //pre_fprintf(indent,outfile,"  return PARSE_ERROR;\n\n");

    //Loop
    pre_fprintf(indent,outfile,"/* Extract count of list */\n");
    pre_fprintf(indent,outfile,"int tlen;\n");
    pre_fprintf(indent,outfile,"while((tlen=scGetListItem(q,tbuffer)) > 0 && VALIDSTRBUF(tbuffer))\n");
    pre_fprintf(indent,outfile,"{\n");
    pre_fprintf(indent,outfile,"  void *tmp%d=CALLOC(%d,sizeof(%s));\n",count,dt->size > 0 ? dt->size : 1,dt->type==SC_STRUCT ? dt->typeName:typeStrs[dt->type]);
    pre_fprintf(indent,outfile,"  q+=tlen;\n");

    tdt.premods ^= SC_LISTOF;
    char nbase[100];

    switch(tdt.type)
    {
        case SC_STRUCT:
        case SC_RAW:
        case SC_FLOAT:
        case SC_DOUBLE:
        case SC_SHORT:
        case SC_LONG:
        case SC_CHAR:
            if(tdt.size <=0 && !tdt.star)
                strcpy(nbase,"(*");
            else
                strcpy(nbase,"(");
        break;
    }
    if(tdt.type==SC_CHAR && (tdt.size >0 || tdt.star))
        sprintf(tdt.name,"(tmp%d))",count);
    else
        sprintf(tdt.name,"((%s *)tmp%d))",tdt.type==SC_STRUCT?dt->typeName:typeStrs[tdt.type],count);

    sc=count;
    decodeCSVType(p,&tdt,outfile,nbase,indent+1);

    pre_fprintf(indent,outfile,"  AddLinkedList(&(%s%s),tmp%d);\n",base,dt->name,sc);
    pre_fprintf(indent,outfile,"}\n");
    pre_fprintf(indent,outfile,"if(tlen < 0)\n");
    pre_fprintf(indent,outfile,"  return PARSE_ERROR;\n");
    pre_fprintf(--indent,outfile,"}\n");
}
void decodeCSVArrayOf(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
{
    dataType tdt;
    int sc=0;
    memcpy(&tdt,dt,sizeof(dataType));
    count++;
    // Get size of array
    pre_fprintf(indent++,outfile,"{\n");
    pre_fprintf(indent,outfile,"unsigned long arrayindex=0;\n");
    pre_fprintf(indent,outfile,"unsigned long arraysize=0;\n");
    pre_fprintf(indent,outfile,"void *tmp%d=NULL;\n\n",count);

    //Initialise
    pre_fprintf(indent,outfile,"InitDynamicArray(&(%s%s),sizeof(%s),arraysize);\n",base,dt->name,dt->type==SC_STRUCT ? dt->typeName:typeStrs[dt->type]);
    pre_fprintf(indent,outfile,"tmp%d=CALLOC(%d,sizeof(%s));\n\n",count,dt->size > 0 ? dt->size : 1,dt->type==SC_STRUCT ? dt->typeName:typeStrs[dt->type]);

    //Size
    pre_fprintf(indent,outfile,"/* Extract size of array */\n");
    pre_fprintf(indent,outfile,"memcpy(&tshort,&data[index],sizeof(short));\n");
    pre_fprintf(indent,outfile,"arraysize=ntohs(tshort);\n");
    pre_fprintf(indent,outfile,"index+=sizeof(short);\n\n");

    //Loop
    pre_fprintf(indent,outfile,"/* Extract array data */\n");
    pre_fprintf(indent,outfile,"for(arrayindex=0;arrayindex<arraysize;arrayindex++)\n");
    pre_fprintf(indent,outfile,"{\n");

    tdt.premods ^= SC_LISTOF;
    char nbase[100];

    switch(tdt.type)
    {
        case SC_RAW:
        case SC_SHORT:
        case SC_LONG:
        case SC_STRUCT:
            strcpy(nbase,"(*");
        break;
        case SC_CHAR:
            strcpy(nbase,"(");
        break;
    }

    sprintf(tdt.name,"((%s *)tmp%d))",dt->type==SC_STRUCT ? dt->typeName:typeStrs[dt->type],count);
    sc=count;
    decodeCSVType(p,&tdt,outfile,nbase,indent+1);

    pre_fprintf(indent,outfile,"  AddDynamicArray(&(%s%s),1,tmp%d);\n",base,dt->name,sc);
    pre_fprintf(indent,outfile,"}\n");
    pre_fprintf(indent,outfile,"FREE(tmp%d);\n",count);
    pre_fprintf(--indent,outfile,"}\n");
}

void decodeCSVChar(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
{
    if(dt->star && dt->size > 0)
    {
    }
    else if(dt->star)
    {
        pre_fprintf(indent,outfile,"/* Extract char * %s */\n",dt->name);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"int tlen=strlen((const char *)tbuffer)+1;\n");
        pre_fprintf(indent,outfile,"if((%s%s=(char *)malloc(tlen))==NULL)\n",base,dt->name);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"  gDecode_Error_Message=\"%s%s\";\n",base,dt->name);
        pre_fprintf(indent,outfile,"  return MALLOC_FAILED;\n");
        pre_fprintf(indent,outfile,"}\n");
        pre_fprintf(indent,outfile,"memcpy(%s%s,tbuffer,tlen);\n",base,dt->name);
        pre_fprintf(indent,outfile,"}\n");
    }
    else if(dt->size > 0)
    {
        pre_fprintf(indent,outfile,"/* Extract char array[%d] %s */\n",dt->size,dt->name);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"int tlen=strlen(tbuffer);\n");
        pre_fprintf(indent,outfile,"if(tlen > %d)\n",dt->size);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"  gDecode_Error_Message=\"%s%s\";\n",base,dt->name);
        pre_fprintf(indent,outfile,"  return BUFFER_OVERFLOW;\n");
        pre_fprintf(indent,outfile,"}\n");
        pre_fprintf(indent,outfile,"memcpy(%s%s,tbuffer,tlen+1);\n",base,dt->name);
        pre_fprintf(indent,outfile,"}\n");
    }
    else
    {
        pre_fprintf(indent,outfile,"/* Extract char %s */\n",dt->name);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"int tlen=strlen(tbuffer)+1);\n");
        pre_fprintf(indent,outfile,"if(tlen > 2)\n");
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"  gDecode_Error_Message=\"%s%s\";\n",base,dt->name);
        pre_fprintf(indent,outfile,"  return BUFFER_OVERFLOW;\n");
        pre_fprintf(indent,outfile,"}\n");
        pre_fprintf(indent,outfile,"%s%s=*tbuffer;\n\n",base,dt->name);
        pre_fprintf(indent,outfile,"}\n");
    }
}
void decodeCSVSraw(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
{
    if(dt->star && dt->size > 0)
    {
    }
    else if(dt->star)
    {
    }
    else if(dt->size > 0)
    {
    }
    else
    {
        pre_fprintf(indent,outfile,"/* Extract unsigned short %sSize */\n",dt->name);
        pre_fprintf(indent,outfile,"%s%s.size=strlen(tbuffer)/2;\n",base,dt->name);
        pre_fprintf(indent,outfile,"/* Extract sraw *%s */\n",dt->name);
        pre_fprintf(indent,outfile,"if(%s%s.size>0)\n",base,dt->name);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"  %s%s.value=(unsigned char *)calloc(1,%s%s.size);\n",base,dt->name,base,dt->name);
        pre_fprintf(indent,outfile,"  tshort=0;\n");
        pre_fprintf(indent,outfile,"  while(tshort < %s%s.size && sscanf(&tbuffer[tshort++*2],\"%%02x\",&%s%s.value[tshort]));\n",base,dt->name,base,dt->name);
        pre_fprintf(indent,outfile,"  if(tshort < %s%s.size)return PARSE_ERROR;\n",base,dt->name);
        pre_fprintf(indent,outfile,"}\n");
        pre_fprintf(indent,outfile,"else\n");
        pre_fprintf(indent,outfile,"  %s%s.value=NULL;\n",base,dt->name);
    }
}
void decodeCSVRaw(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
{
    if(dt->star && dt->size > 0)
    {
    }
    else if(dt->star)
    {
    }
    else if(dt->size > 0)
    {
    }
    else
    {
        pre_fprintf(indent,outfile,"/* Extract unsigned short %sSize */\n",dt->name);
        pre_fprintf(indent,outfile,"%s%s.size=strlen(tbuffer)/2;\n",base,dt->name);
        pre_fprintf(indent,outfile,"/* Extract sraw *%s */\n",dt->name);
        pre_fprintf(indent,outfile,"if(%s%s.size>0)\n",base,dt->name);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"  %s%s.value=(unsigned char *)calloc(1,%s%s.size);\n",base,dt->name,base,dt->name);
        pre_fprintf(indent,outfile,"  tshort=0;\n");
        pre_fprintf(indent,outfile,"  while(tshort < %s%s.size && sscanf(&tbuffer[tshort*2],\"%%02x\",&tulong))%s%s.value[tshort++]=tulong;\n",base,dt->name,base,dt->name);
        pre_fprintf(indent,outfile,"  if(tshort < %s%s.size)return PARSE_ERROR;\n",base,dt->name);
        pre_fprintf(indent,outfile,"}\n");
        pre_fprintf(indent,outfile,"else\n");
        pre_fprintf(indent,outfile,"  %s%s.value=NULL;\n",base,dt->name);
    }
}
void decodeCSVShort(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
{
    if(dt->star && dt->size > 0)
    {
    }
    else if(dt->star)
    {
    }
    else if(dt->size > 0)
    {
        pre_fprintf(indent,outfile,"/* Extract short[%d] %s */\n",dt->size,dt->name);
        pre_fprintf(indent++,outfile,"{\n");
        pre_fprintf(indent,outfile,"char tbuffer2[24576];\n");
        pre_fprintf(indent,outfile,"strcpy(tbuffer2,tbuffer);\n");
        pre_fprintf(indent,outfile,"unsigned char *q=(unsigned char *)tbuffer2;\n");
        //pre_fprintf(indent,outfile,"if(*q!='{')\n");
        //pre_fprintf(indent,outfile,"  return PARSE_ERROR;\n\n");

        //Loop
        pre_fprintf(indent,outfile,"for(short tshort=0;tshort < %d;tshort++)\n",dt->size);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"  int tlen;\n");
        pre_fprintf(indent,outfile,"  if((tlen=scGetListItem(q,tbuffer)) <= 0 || !VALIDSTR(tbuffer))\n");
        pre_fprintf(indent,outfile,"    return PARSE_ERROR;\n\n");
        pre_fprintf(indent,outfile,"  q+=tlen;\n");
        pre_fprintf(indent,outfile,"  sscanf(tbuffer,\"%%hd\",&(%s%s[tshort]));\n",base,dt->name);
        pre_fprintf(indent,outfile,"}\n");
        pre_fprintf(--indent,outfile,"}\n");
    }
    else
    {
        pre_fprintf(indent,outfile,"/* Extract short %s */\n",dt->name);
        pre_fprintf(indent,outfile,"if(sscanf(tbuffer,\"%%hd\",&(%s%s))!=1)\n",base,dt->name);
        pre_fprintf(indent,outfile,"  return PARSE_ERROR;\n\n");
    }
}
void decodeCSVLong(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
{
    if(dt->star && dt->size > 0)
    {
    }
    else if(dt->star)
    {
    }
    else if(dt->size > 0)
    {
        pre_fprintf(indent,outfile,"/* Extract long[%d] %s */\n",dt->size,dt->name);
        pre_fprintf(indent++,outfile,"{\n");
        pre_fprintf(indent,outfile,"char tbuffer2[24576];\n");
        pre_fprintf(indent,outfile,"strcpy(tbuffer2,tbuffer);\n");
        pre_fprintf(indent,outfile,"unsigned char *q=(unsigned char *)tbuffer2;\n");
        //pre_fprintf(indent,outfile,"if(*q!='{')\n");
        //pre_fprintf(indent,outfile,"  return PARSE_ERROR;\n\n");

        //Loop
        pre_fprintf(indent,outfile,"for(short tshort=0;tshort < %d;tshort++)\n",dt->size);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"  int tlen;\n");
        pre_fprintf(indent,outfile,"  if((tlen=scGetListItem(q,tbuffer)) <= 0 || !VALIDSTR(tbuffer))\n");
        pre_fprintf(indent,outfile,"    return PARSE_ERROR;\n\n");
        pre_fprintf(indent,outfile,"  q+=tlen;\n");
        pre_fprintf(indent,outfile,"  sscanf(tbuffer,\"%%ld\",&(%s%s[tshort]));\n",base,dt->name);
        pre_fprintf(indent,outfile,"}\n");
        pre_fprintf(--indent,outfile,"}\n");
    }
    else
    {
        pre_fprintf(indent,outfile,"/* Extract long %s */\n",dt->name);
        pre_fprintf(indent,outfile,"if(sscanf(tbuffer,\"%%ld\",&(%s%s))!=1)\n",base,dt->name);
        pre_fprintf(indent,outfile,"  return PARSE_ERROR;\n\n");
    }
}
void decodeCSVFloat(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
{
    if(dt->star && dt->size > 0)
    {
    }
    else if(dt->star)
    {
    }
    else if(dt->size > 0)
    {
        pre_fprintf(indent,outfile,"/* Extract float[%d] %s */\n",dt->size,dt->name);
        pre_fprintf(indent++,outfile,"{\n");
        pre_fprintf(indent,outfile,"char tbuffer2[24576];\n");
        pre_fprintf(indent,outfile,"strcpy(tbuffer2,tbuffer);\n");
        pre_fprintf(indent,outfile,"unsigned char *q=(unsigned char *)tbuffer2;\n");
        //pre_fprintf(indent,outfile,"if(*q++!='{')\n");
        //pre_fprintf(indent,outfile,"  return PARSE_ERROR;\n\n");

        //Loop
        pre_fprintf(indent,outfile,"for(tshort=0;tshort < %d;tshort++)\n",dt->size);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"  int tlen;\n");
        pre_fprintf(indent,outfile,"  if((tlen=scGetListItem(q,tbuffer)) <= 0 || !VALIDSTR(tbuffer))\n");
        pre_fprintf(indent,outfile,"    return PARSE_ERROR;\n\n");
        pre_fprintf(indent,outfile,"  q+=tlen;\n");
        pre_fprintf(indent,outfile,"  sscanf(tbuffer,\"%%f\",&(%s%s[tshort]));\n",base,dt->name);
        pre_fprintf(indent,outfile,"}\n");
//      pre_fprintf(indent,outfile,"if(*q++!='}')\n");
//      pre_fprintf(indent,outfile,"  return PARSE_ERROR;\n\n");
        pre_fprintf(--indent,outfile,"}\n");
    }
    else
    {
        pre_fprintf(indent,outfile,"/* Extract float %s */\n",dt->name);
        pre_fprintf(indent,outfile,"if(sscanf(tbuffer,\"%%f\",&(%s%s))!=1)\n",base,dt->name);
        pre_fprintf(indent,outfile,"  return PARSE_ERROR;\n\n");
    }
}
void decodeCSVDouble(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
{
    if(dt->star && dt->size > 0)
    {
    }
    else if(dt->star)
    {
    }
    else if(dt->size > 0)
    {
        pre_fprintf(indent,outfile,"/* Extract double[%d] %s */\n",dt->size,dt->name);
        pre_fprintf(indent++,outfile,"{\n");
        pre_fprintf(indent,outfile,"char tbuffer2[24576];\n");
        pre_fprintf(indent,outfile,"strcpy(tbuffer2,tbuffer);\n");
        pre_fprintf(indent,outfile,"unsigned char *q=(unsigned char *)tbuffer2;\n");
        //pre_fprintf(indent,outfile,"if(*q!='{')\n");
        //pre_fprintf(indent,outfile,"  return PARSE_ERROR;\n\n");

        //Loop
        pre_fprintf(indent,outfile,"for(short tshort=0;tshort < %d;tshort++)\n",dt->size);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"  int tlen;\n");
        pre_fprintf(indent,outfile,"  if((tlen=scGetListItem(q,tbuffer)) <= 0 || !VALIDSTR(tbuffer))\n");
        pre_fprintf(indent,outfile,"    return PARSE_ERROR;\n\n");
        pre_fprintf(indent,outfile,"  q+=tlen;\n");
        pre_fprintf(indent,outfile,"  sscanf(tbuffer,\"%%lf\",&(%s%s[tshort]));\n",base,dt->name);
        pre_fprintf(indent,outfile,"}\n");
        pre_fprintf(--indent,outfile,"}\n");
    }
    else
    {
        pre_fprintf(indent,outfile,"/* Extract double %s */\n",dt->name);
        pre_fprintf(indent,outfile,"if(sscanf(tbuffer,\"%%lf\",&(%s%s))!=1)\n",base,dt->name);
        pre_fprintf(indent,outfile,"  return PARSE_ERROR;\n\n");
    }
}
void decodeCSVStruct(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
{
    if(dt->star && dt->size > 0)
    {
    }
    else if(dt->star)
    {
    }
    else if(dt->size > 0)
    {
    }
    else
    {
        pre_fprintf(indent,outfile,"/* Extract structure %s of type %s*/\n",dt->name,dt->typeName);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"short tshort=0;\n");
        pre_fprintf(indent,outfile,"short addonindex=0;\n");
//      pre_fprintf(indent,outfile,"if(tbuffer[tshort++]!='{')\n");
//      pre_fprintf(indent,outfile,"  return PARSE_ERROR;\n\n");
        pre_fprintf(indent,outfile,"if((addonindex=decodeCSV_%s_Message(&%s%s,(unsigned char *)&tbuffer[tshort])) < 0)\n",dt->typeName,base,dt->name);
        pre_fprintf(indent,outfile,"  return addonindex;\n");
        pre_fprintf(indent,outfile,"else\n");
        pre_fprintf(indent,outfile,"  tshort+=addonindex;\n");
        pre_fprintf(indent,outfile,"}\n");
//      pre_fprintf(indent,outfile,"if(tbuffer[tshort++]!='}')\n");
//      pre_fprintf(indent,outfile,"  return PARSE_ERROR;\n\n");
//      pre_fprintf(indent,outfile,"index+=addonindex;\n");
    }
}
