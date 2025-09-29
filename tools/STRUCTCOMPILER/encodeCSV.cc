#include "structCompiler.h"

static unsigned int count=0;

void encodeCSVType(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void encodeCSVStruct(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void encodeCSVLong(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void encodeCSVShort(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void encodeCSVRaw(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void encodeCSVSraw(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void encodeCSVChar(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void encodeCSVListOf(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void encodeCSVArrayOf(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void encodeCSVFloat(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void encodeCSVDouble(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void encodeCSVStructure(protocol* p,dataStruct* ds,FILE *outfile,char *base,int indent);


int writeEncodeCSVRoutine(protocol* p,FILE *outfile)
{
    int retval=true;
    char base[2048];

    writeEscapeRoutines(outfile);
    for (auto ds : p->dataStructs)
    {
        if(ds->externStruct==0)
        {
            sprintf(base,"p->");

            fprintf(outfile,
                "int encodeCSV_%s_Message(%s* p, unsigned char* data, int maxbuflen)\n"
                "{\n"
                "  int index=0;\n",
                ds->name, ds->name);
            fprintf(outfile,"\tif(!p ) return 0;\n\n");

            if(ds->versionCheck && gVersion > 0.0)
            {
                fprintf(outfile,"  if(gSCVersionTmp_%s > 0.0 && gSCVersion_%s > 0.0) {\n",gName,gName);
                fprintf(outfile,"    // EncodeCSV Version Float\n");
                fprintf(outfile,"    char tbuffer[40];\n");
                fprintf(outfile,"    sprintf(tbuffer, \"%%f\", gSCVersion_%s);\n", gName);
                fprintf(outfile,"    if ((strlen(tbuffer)) > maxbuflen) {\n");
                fprintf(outfile,"       gDecode_Error_Message=\"buffer not even big enough for version\";\n");
                fprintf(outfile,"       return BUFFER_OVERFLOW;\n");
                fprintf(outfile,"    }\n");
                fprintf(outfile,"    strcpy((char*)&data[index], tbuffer);\n");
                fprintf(outfile,"    index+=strlen(tbuffer);\n");
                fprintf(outfile,"  }\n");
            }

            encodeCSVStructure(p,ds,outfile,base,1);

            fprintf(outfile,"  return index;\n");
            fprintf(outfile,"}\n");
        }
    }
    return retval;
}

void encodeCSVStructure(protocol* p,dataStruct* ds,FILE *outfile,char *base,int indent)
{
    // Union processing
    if(ds->isunion)
    {
        int index=0;
        dataType* dt = ds->choice;
        encodeCSVType(p,dt,outfile,base,indent);

        pre_fprintf(indent,outfile,"switch(%s%s)\n",base,dt->name);
        pre_fprintf(indent,outfile,"{\n");
        indent++;
        strcat(base,"u.");

        bool need_comma = false;
        for (auto dt : ds->dataTypes) {
            pre_fprintf(indent,outfile,"case %d:\n",index);
            pre_fprintf(indent,outfile,"{\n");
            indent++;
            scprint(2, "premod=%d star=%d type=%s postmod = %d size = %d name = %s\n",dt->premods,dt->star,dt->type==SC_STRUCT?dt->typeName:typeStrs[dt->type],dt->postmods,dt->size,dt->name);

            if (need_comma)
                pre_fprintf(indent,outfile,"data[index++]=',';\n");
            else
                need_comma = true;

            optionalCheckStart("p",dt,ds,&indent,outfile);

            if(dt->premods & SC_LISTOF)
                encodeCSVListOf(p,dt,outfile,base,indent);
            else if(dt->premods & SC_ARRAYOF)
                encodeCSVArrayOf(p,dt,outfile,base,indent);
            else
                encodeCSVType(p,dt,outfile,base,indent);

            optionalCheckEnd(dt,ds,&indent,outfile);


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
        pre_fprintf(indent,outfile,"/* EncodeCSV %s structure */\n",ds->name);
        bool need_comma = false;
        for (auto dt : ds->dataTypes)
        {
            scprint(2, "premod=%d star=%d type=%s postmod = %d size = %d name = %s\n",dt->premods,dt->star,dt->type==SC_STRUCT?dt->typeName:typeStrs[dt->type],dt->postmods,dt->size,dt->name);

            if (need_comma)
                pre_fprintf(indent,outfile,"data[index++]=',';\n");
            else
                need_comma = true;

            optionalCheckStart("p",dt,ds,&indent,outfile);

            if(dt->premods & SC_LISTOF)
                encodeCSVListOf(p,dt,outfile,base,indent);
            else if(dt->premods & SC_ARRAYOF)
                encodeCSVArrayOf(p,dt,outfile,base,indent);
            else
                encodeCSVType(p,dt,outfile,base,indent);

            optionalCheckEnd(dt,ds,&indent,outfile);
        }
    }
    //pre_fprintf(indent,outfile,"if(data[index-1]==',') index--;\n");
}


void encodeCSVType(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
{
    switch(dt->type)
    {
        case SC_CHAR:
            encodeCSVChar(p,dt,outfile,base,indent);
        break;
        case SC_RAW:
            encodeCSVRaw(p,dt,outfile,base,indent);
        break;
        case SC_SRAW:
            encodeCSVSraw(p,dt,outfile,base,indent);
        break;
        case SC_SHORT:
            encodeCSVShort(p,dt,outfile,base,indent);
        break;
        case SC_LONG:
            encodeCSVLong(p,dt,outfile,base,indent);
        break;
        case SC_FLOAT:
            encodeCSVFloat(p,dt,outfile,base,indent);
        break;
        case SC_DOUBLE:
            encodeCSVDouble(p,dt,outfile,base,indent);
        break;
        case SC_STRUCT:
            encodeCSVStruct(p,dt,outfile,base,indent);
        break;
    }
}
void encodeCSVListOf(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
{
    dataType tdt;
    memcpy(&tdt,dt,sizeof(dataType));

    // Set count of list
    pre_fprintf(indent,outfile,"data[index++]='{';\n\n");

    //Loop
    pre_fprintf(indent,outfile,"/* Extract list data */\n");
    pre_fprintf(indent,outfile,"for (ListNode* list=%s%s.head; list!=0; list=list->next) {\n",base,dt->name);
    pre_fprintf(indent,outfile,"  void *tmp%d=(%s *)list->data;\n",count,dt->type==SC_STRUCT ? dt->typeName:typeStrs[dt->type]);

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
        sprintf(tdt.name,"(tmp%d))",count++);
    else
        sprintf(tdt.name,"((%s *)tmp%d))",tdt.type==SC_STRUCT?dt->typeName:typeStrs[tdt.type],count++);

    encodeCSVType(p,&tdt,outfile,nbase,indent+1);

    pre_fprintf(indent,outfile,"if (list->next) data[index++]=',';\n\n");
    pre_fprintf(indent,outfile,"}\n\n");
    pre_fprintf(indent,outfile,"data[index++]='}';\n\n");
}
void encodeCSVArrayOf(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
{
    dataType tdt;
    memcpy(&tdt,dt,sizeof(dataType));

    pre_fprintf(indent,outfile,"data[index++]='{';\n\n");

    //Loop
    pre_fprintf(indent,outfile,"/* Extract array data */\n");
    pre_fprintf(indent,outfile,"for (int arrayindex=0; arrayindex<arraysize; arrayindex++) {\n",base,dt->name);
    pre_fprintf(indent,outfile,"  tmp%d=(%s *)ElemDynamicArray(&(%s%s),arrayindex);\n",count,dt->type==SC_STRUCT ? dt->typeName:typeStrs[dt->type],base,dt->name);

    tdt.premods ^= SC_ARRAYOF;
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
    sprintf(tdt.name,"((%s *)tmp%d))",dt->type==SC_STRUCT ? dt->typeName:typeStrs[dt->type],count++);
    encodeCSVType(p,&tdt,outfile,nbase,indent+1);

    pre_fprintf(indent,outfile,"if ((arrayindex+1)<arraysize) data[index++]=',';\n\n");
    pre_fprintf(indent,outfile,"}\n\n");
    pre_fprintf(indent,outfile,"data[index++]='}';\n\n");
}

void encodeCSVChar(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
{
    if(dt->star && dt->size > 0)
    {
    }
    else if(dt->star)
    {
        pre_fprintf(indent,outfile,"/* EncodeCSV char * %s */\n",dt->name);
        pre_fprintf(indent,outfile,"if(VALIDSTR(%s%s)) {\n",base,dt->name);
        pre_fprintf(indent,outfile,"  const size_t sz = strlen((const char *)%s%s);\n",base,dt->name);
        pre_fprintf(indent,outfile,"  if((index+sz ) > maxbuflen) {\n",base,dt->name);
        pre_fprintf(indent,outfile,"    gDecode_Error_Message=\"%s%s\";\n",base,dt->name);
        pre_fprintf(indent,outfile,"    return BUFFER_OVERFLOW;\n");
        pre_fprintf(indent,outfile,"  }\n");
        pre_fprintf(indent,outfile,"  index+=escape_strcpy((char *)&data[index],%s%s);\n",base,dt->name);
        pre_fprintf(indent,outfile,"}\n");
        pre_fprintf(indent,outfile,"else\n");
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"  strcpy((char*)&data[index],\"NULL\");\n");
        pre_fprintf(indent,outfile,"  index+=4;\n\n",dt->name);
        pre_fprintf(indent,outfile,"}\n");
    }
    else if(dt->size > 0)
    {
        pre_fprintf(indent,outfile,"/* EncodeCSV char array[%d] %s */\n",dt->size,dt->name);
        pre_fprintf(indent,outfile,"if(index + strlen((const char *)%s%s) > maxbuflen)\n",base,dt->name);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"  gDecode_Error_Message=\"%s%s\";\n",base,dt->name);
        pre_fprintf(indent,outfile,"  return BUFFER_OVERFLOW;\n");
        pre_fprintf(indent,outfile,"}\n");
        pre_fprintf(indent,outfile,"index+=escape_strcpy((char *)&data[index],%s%s);\n",base,dt->name);
    }
    else
    {
        pre_fprintf(indent,outfile,"/* EncodeCSV char %s */\n",dt->name);
        pre_fprintf(indent,outfile,"if((index+sizeof(char)) > maxbuflen)\n",dt->name);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"  gDecode_Error_Message=\"%s%s\";\n",base,dt->name);
        pre_fprintf(indent,outfile,"  return BUFFER_OVERFLOW;\n");
        pre_fprintf(indent,outfile,"}\n");
        pre_fprintf(indent,outfile,"index+=escape_strchar((char *)&data[index],%s%s);\n\n",base,dt->name);
    }
}
void encodeCSVSraw(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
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
        pre_fprintf(indent,outfile,"/* EncodeCSV sraw %s */\n",dt->name);
        pre_fprintf(indent,outfile,"{ short tshort=%s%s.size;\n",base,dt->name);
        pre_fprintf(indent,outfile,"  if(index + (tlen=tshort*sizeof(short)) > maxbuflen)\n");
        pre_fprintf(indent,outfile,"  {\n");
        pre_fprintf(indent,outfile,"    gDecode_Error_Message=\"%s%s\";\n",base,dt->name);
        pre_fprintf(indent,outfile,"    return BUFFER_OVERFLOW;\n");
        pre_fprintf(indent,outfile,"  }\n");
        pre_fprintf(indent,outfile,"  for(int i=0;i<tshort;i++)\n");
        pre_fprintf(indent,outfile,"    sprintf((char*)&data[index],\"%%02X\",%s%s.value[i]),index+=2;\n",base,dt->name);
        pre_fprintf(indent,outfile,"}\n");
    }
}
void encodeCSVRaw(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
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
        pre_fprintf(indent,outfile,"/* EncodeCSV raw %s */\n",dt->name);
        pre_fprintf(indent,outfile,"{ unsigned long tulong=%s%s.size;\n",base,dt->name);
        pre_fprintf(indent,outfile,"if(index + (tlen=tulong*sizeof(short)) > maxbuflen)\n");
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"  gDecode_Error_Message=\"%s%s\";\n",base,dt->name);
        pre_fprintf(indent,outfile,"  return BUFFER_OVERFLOW;\n");
        pre_fprintf(indent,outfile,"}\n");
        pre_fprintf(indent,outfile,"for(int i=0;i<tulong;i++)\n");
        pre_fprintf(indent,outfile,"  sprintf((char*)&data[index],\"%%02X\",%s%s.value[i]),index+=2;\n",base,dt->name);
        pre_fprintf(indent,outfile,"}\n");
    }
}

void encodeCSVShort(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
{
    if(dt->star && dt->size > 0)
    {
    }
    else if(dt->star)
    {
    }
    else if(dt->size > 0)
    {
        pre_fprintf(indent,outfile,"data[index++]=',';\n\n");
        pre_fprintf(indent,outfile,"/* EncodeCSV short[%d] %s */\n",dt->size,dt->name);
        pre_fprintf(indent,outfile,"data[index++]='{';\n");
        pre_fprintf(indent,outfile,"for(short tshort=0;tshort < %d;tshort++)\n",dt->size);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"  char tbuffer[40];\n");
        pre_fprintf(indent,outfile,"  sprintf(tbuffer,\"%%hd\",%s%s[tshort]);\n",base,dt->name);
        pre_fprintf(indent,outfile,"  if(index+strlen(tbuffer) > maxbuflen)\n",dt->name);
        pre_fprintf(indent,outfile,"  {\n");
        pre_fprintf(indent,outfile,"    gDecode_Error_Message=\"%s%s\";\n",base,dt->name);
        pre_fprintf(indent,outfile,"    return BUFFER_OVERFLOW;\n");
        pre_fprintf(indent,outfile,"  }\n");
        pre_fprintf(indent,outfile,"  strcpy((char*)&data[index],tbuffer);\n",dt->name);
        pre_fprintf(indent,outfile,"  index+=strlen(tbuffer);\n\n");
        pre_fprintf(indent,outfile,"  if((tshort+1)< %d)data[index++]=',';\n\n",dt->size);
        pre_fprintf(indent,outfile,"}\n");
        pre_fprintf(indent,outfile,"data[index++]='}';\n");
    }
    else
    {
        pre_fprintf(indent,outfile,"/* EncodeCSV short %s*/\n",dt->name);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"  char tbuffer[40];\n");
        pre_fprintf(indent,outfile,"sprintf(tbuffer,\"%%hd\",%s%s);\n",base,dt->name);
        pre_fprintf(indent,outfile,"if(index+strlen(tbuffer) > maxbuflen)\n",dt->name);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"  gDecode_Error_Message=\"%s%s\";\n",base,dt->name);
        pre_fprintf(indent,outfile,"  return BUFFER_OVERFLOW;\n");
        pre_fprintf(indent,outfile,"}\n");
        pre_fprintf(indent,outfile,"strcpy((char*)&data[index],tbuffer);\n",dt->name);
        pre_fprintf(indent,outfile,"index+=strlen(tbuffer);\n\n");
        pre_fprintf(indent,outfile,"}\n");
    }
}
void encodeCSVLong(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
{
    if(dt->star && dt->size > 0)
    {
    }
    else if(dt->star)
    {
    }
    else if(dt->size > 0)
    {
        pre_fprintf(indent,outfile,"/* EncodeCSV long[%d] %s */\n",dt->size,dt->name);
        pre_fprintf(indent,outfile,"data[index++]='{';\n");
        pre_fprintf(indent,outfile,"for(unsigned long tulong=0; tulong < %d; tulong++)\n",dt->size);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"  char tbuffer[40];\n");
        pre_fprintf(indent,outfile,"  sprintf(tbuffer,\"%%hd\",%s%s[tulong]);\n",base,dt->name);
        pre_fprintf(indent,outfile,"  if((tlen=index+strlen(tbuffer)) > maxbuflen)\n",dt->name);
        pre_fprintf(indent,outfile,"  {\n");
        pre_fprintf(indent,outfile,"    gDecode_Error_Message=\"%s%s\";\n",base,dt->name);
        pre_fprintf(indent,outfile,"    return BUFFER_OVERFLOW;\n");
        pre_fprintf(indent,outfile,"  }\n");
        pre_fprintf(indent,outfile,"  strcpy((char*)&data[index],tbuffer);\n",dt->name);
        pre_fprintf(indent,outfile,"  index+=strlen(tbuffer);\n\n");
        pre_fprintf(indent,outfile,"  if((tulong+1)< %d)data[index++]=',';\n\n",dt->size);
        pre_fprintf(indent,outfile,"}\n");
        pre_fprintf(indent,outfile,"data[index++]='}';\n");
    }
    else
    {
        pre_fprintf(indent,outfile,"/* EncodeCSV long %s */\n",dt->name);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"  char tbuffer[40];\n");
        pre_fprintf(indent,outfile,"  sprintf(tbuffer,\"%%ld\",%s%s);\n",base,dt->name);
        pre_fprintf(indent,outfile,"if(index+strlen(tbuffer) > maxbuflen)\n",dt->name);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"  gDecode_Error_Message=\"%s%s\";\n",base,dt->name);
        pre_fprintf(indent,outfile,"  return BUFFER_OVERFLOW;\n");
        pre_fprintf(indent,outfile,"}\n");
        pre_fprintf(indent,outfile,"strcpy((char*)&data[index],tbuffer);\n");
        pre_fprintf(indent,outfile,"index+=strlen(tbuffer);\n\n");
        pre_fprintf(indent,outfile,"}\n");
    }

}
void encodeCSVFloat(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
{
    if(dt->star && dt->size > 0)
    {
    }
    else if(dt->star)
    {
    }
    else if(dt->size > 0)
    {
        pre_fprintf(indent,outfile,"/* EncodeCSV float[%d] %s */\n",dt->size,dt->name);
        pre_fprintf(indent,outfile,"data[index++]='{';\n");
        pre_fprintf(indent,outfile,"for(unsigned long tulong=0;tulong < %d;tulong++)\n",dt->size);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"  char tbuffer[40];\n");
        pre_fprintf(indent,outfile,"  sprintf(tbuffer,\"%%f\",%s%s[tulong]);\n",base,dt->name);
        pre_fprintf(indent,outfile,"  if(index+strlen(tbuffer) > maxbuflen)\n",dt->name);
        pre_fprintf(indent,outfile,"  {\n");
        pre_fprintf(indent,outfile,"    gDecode_Error_Message=\"%s%s\";\n",base,dt->name);
        pre_fprintf(indent,outfile,"    return BUFFER_OVERFLOW;\n");
        pre_fprintf(indent,outfile,"  }\n");
        pre_fprintf(indent,outfile,"  strcpy((char*)&data[index],tbuffer);\n",dt->name);
        pre_fprintf(indent,outfile,"  index+=strlen(tbuffer);\n\n");
        pre_fprintf(indent,outfile,"  if((tulong+1)< %d)data[index++]=',';\n\n",dt->size);
        pre_fprintf(indent,outfile,"}\n");
        pre_fprintf(indent,outfile,"data[index++]='}';\n");
    }
    else
    {
        pre_fprintf(indent,outfile,"/* EncodeCSV float %s */\n",dt->name);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"  char tbuffer[40];\n");
        pre_fprintf(indent,outfile,"  sprintf(tbuffer,\"%%f\",%s%s);\n",base,dt->name);
        pre_fprintf(indent,outfile,"if(index + strlen(tbuffer) > maxbuflen)\n",dt->name);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"  gDecode_Error_Message=\"%s%s\";\n",base,dt->name);
        pre_fprintf(indent,outfile,"  return BUFFER_OVERFLOW;\n");
        pre_fprintf(indent,outfile,"}\n");
        pre_fprintf(indent,outfile,"strcpy((char*)&data[index],tbuffer);\n");
        pre_fprintf(indent,outfile,"index+=strlen(tbuffer);\n\n");
        pre_fprintf(indent,outfile,"}\n");
    }

}
void encodeCSVDouble(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
{
    if(dt->star && dt->size > 0)
    {
    }
    else if(dt->star)
    {
    }
    else if(dt->size > 0)
    {
        pre_fprintf(indent,outfile,"/* EncodeCSV double[%d] %s */\n",dt->size,dt->name);
        pre_fprintf(indent,outfile,"data[index++]='{';\n");
        pre_fprintf(indent,outfile,"for(unsigned long tulong=0;tulong < %d;tulong++)\n",dt->size);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"  char tbuffer[40];\n");
        pre_fprintf(indent,outfile,"  sprintf(tbuffer,\"%%f\",%s%s[tulong]);\n",base,dt->name);
        pre_fprintf(indent,outfile,"  if(index+strlen(tbuffer) > maxbuflen)\n",dt->name);
        pre_fprintf(indent,outfile,"  {\n");
        pre_fprintf(indent,outfile,"    gDecode_Error_Message=\"%s%s\";\n",base,dt->name);
        pre_fprintf(indent,outfile,"    return BUFFER_OVERFLOW;\n");
        pre_fprintf(indent,outfile,"  }\n");
        pre_fprintf(indent,outfile,"  strcpy((char*)&data[index],tbuffer);\n",dt->name);
        pre_fprintf(indent,outfile,"  index+=strlen(tbuffer);\n\n");
        pre_fprintf(indent,outfile,"  if((tulong+1)< %d)data[index++]=',';\n\n",dt->size);
        pre_fprintf(indent,outfile,"}\n");
        pre_fprintf(indent,outfile,"data[index++]='}';\n");
    }
    else
    {
        pre_fprintf(indent,outfile,"/* EncodeCSV double %s */\n",dt->name);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"  char tbuffer[40];\n");
        pre_fprintf(indent,outfile,"  sprintf(tbuffer,\"%%lf\",%s%s);\n",base,dt->name);
        pre_fprintf(indent,outfile,"if(index+strlen(tbuffer) > maxbuflen)\n",dt->name);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"  gDecode_Error_Message=\"%s%s\";\n",base,dt->name);
        pre_fprintf(indent,outfile,"  return BUFFER_OVERFLOW;\n");
        pre_fprintf(indent,outfile,"}\n");
        pre_fprintf(indent,outfile,"strcpy((char*)&data[index],tbuffer);\n");
        pre_fprintf(indent,outfile,"index+=strlen(tbuffer);\n\n");
        pre_fprintf(indent,outfile,"}\n");
    }

}
void encodeCSVStruct(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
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
        pre_fprintf(indent,outfile,"/* EncodeCSV structure %s of type %s*/\n",dt->name,dt->typeName);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"data[index++]='{';\n");
        pre_fprintf(indent,outfile,"const int addonindex=encodeCSV_%s_Message(&%s%s,&data[index],maxbuflen-index);\n", dt->typeName,base,dt->name);
        pre_fprintf(indent,outfile,"if (addonindex < 0)\n");
        pre_fprintf(indent,outfile,"  return addonindex;\n");
        pre_fprintf(indent,outfile,"else\n");
        pre_fprintf(indent,outfile,"  index+=addonindex;\n\n");
        pre_fprintf(indent,outfile,"if(index>maxbuflen)\n");
        pre_fprintf(indent,outfile,"  return BUFFER_OVERFLOW;\n");
        pre_fprintf(indent,outfile,"data[index++]='}';\n");
        pre_fprintf(indent,outfile,"}\n");
    }
}
