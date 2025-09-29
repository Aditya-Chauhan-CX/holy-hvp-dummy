#include "structCompiler.h"

static unsigned int count=0;

void encodeType(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void encodeStruct(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void encodeLong(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void encodeShort(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void encodeRaw(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void encodeSraw(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void encodeChar(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void encodeListOf(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void encodeArrayOf(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void encodeFloat(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void encodeDouble(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);


static
const char* typeNameOf(const dataType& dt) {
    if (dt.type == SC_STRUCT)
        return dt.typeName;
    return typeStrs[dt.type];
}

int writeEncodeRoutine(protocol* p,FILE *outfile)
{
    int retval=true;
    char base[2048];

    for (auto ds : p->dataStructs) {
        if(ds->externStruct==0)
        {
            sprintf(base,"p->");
            fprintf(outfile,
                                "int encode_%s_Message(\n"
                                "    const %s *p,\n"
                                "    unsigned char* data,\n"
                                "    size_t maxbuflen)\n"
                                "{\n"
                                "  size_t index = 0;\n\n",
                                ds->name,
                                ds->name);
            fprintf(outfile,"\tif (p == 0) return 0;\n\n");

            if(ds->versionCheck && gVersion > 0.0)
            {
                fprintf(outfile,"\tif(gSCVersionTmp_%s > 0.0 && gSCVersion_%s > 0.0)\n\t",gName,gName);
                fprintf(outfile,"{\t\t/* Encode Version Float */\n");
                fprintf(outfile,"\t\tuint32_t version;\n");
                fprintf(outfile,"\t\tcopy_float(&version, &gSCVersion_%s);\n",gName);
                fprintf(outfile,"\t\tif((sizeof(version)) > maxbuflen)\n");
                fprintf(outfile,"\t\t{\n");
                fprintf(outfile,"\t\t\tgDecode_Error_Message=\"buffer not even big enough for version\";\n");
                fprintf(outfile,"\t\t\treturn BUFFER_OVERFLOW;\n");
                fprintf(outfile,"\t\t}\n");
                fprintf(outfile,"\t\tmemcpy(&data[index], &version, sizeof(version));\n");
                fprintf(outfile,"\t\tindex+=sizeof(version);\n");
                fprintf(outfile,"\t}\n");
            }

            if(ds->optionalCount > 0)
            {
                if(ds->optionalCount <= 8)
                {
                    fprintf(outfile,"\tif(sizeof(int8_t) > maxbuflen)\n");
                    fprintf(outfile,"\t{\n");
                    fprintf(outfile,"\t\tgDecode_Error_Message=\"buffer not big enough for presence\";\n");
                    fprintf(outfile,"\t\treturn BUFFER_OVERFLOW;\n");
                    fprintf(outfile,"\t}\n");
                    fprintf(outfile,"\tmemcpy(&data[index],&p->_presence_,1);\n");
                    fprintf(outfile,"\tindex+=sizeof(char);\n\n");
                }
                else if(ds->optionalCount <= 16)
                {
                    fprintf(outfile,"\t{\n");
                    fprintf(outfile,"\t\tint16_t n = htons(p->_presence_);\n");
                    fprintf(outfile,"\t\tif((sizeof(int16_t)) > maxbuflen)\n");
                    fprintf(outfile,"\t\t{\n");
                    fprintf(outfile,"\t\t\tgDecode_Error_Message=\"buffer not big enough for presence\";\n");
                    fprintf(outfile,"\t\t\treturn BUFFER_OVERFLOW;\n");
                    fprintf(outfile,"\t\t}\n");
                    fprintf(outfile,"\t\tmemcpy(&data[index], &n, sizeof(n));\n");
                    fprintf(outfile,"\t\tindex += sizeof(n);\n\n");
                    fprintf(outfile,"\t}\n");
                }
                else if(ds->optionalCount <= 32)
                {
                    fprintf(outfile,"\t{\n");
                    fprintf(outfile,"\t\tint32_t n = htonl(p->_presence_);\n");
                    fprintf(outfile,"\t\tif((sizeof(int32_t)) > maxbuflen)\n");
                    fprintf(outfile,"\t\t{\n");
                    fprintf(outfile,"\t\t\tgDecode_Error_Message=\"buffer not big enough for presence\";\n");
                    fprintf(outfile,"\t\t\treturn BUFFER_OVERFLOW;\n");
                    fprintf(outfile,"\t\t}\n");
                    fprintf(outfile,"\t\tmemcpy(&data[index], &tn, sizeof(n));\n");
                    fprintf(outfile,"\t\tindex += sizeof(n);\n\n");
                    fprintf(outfile,"\t}\n");
                }
                else if(ds->optionalCount <= 64)
                {
                    fprintf(outfile,"\t{\n");
                    fprintf(outfile,"\t\tint64_t n;\n");
                    fprintf(outfile,"\t\tcopy_double(&n, &p->_presence_);\n");
                    fprintf(outfile,"\t\tif((sizeof(int64_t)) > maxbuflen)\n");
                    fprintf(outfile,"\t\t{\n");
                    fprintf(outfile,"\t\t\tgDecode_Error_Message=\"buffer not big enough for presence\";\n");
                    fprintf(outfile,"\t\t\treturn BUFFER_OVERFLOW;\n");
                    fprintf(outfile,"\t\t}\n");
                    fprintf(outfile,"\t\tmemcpy(&data[index],&tn,sizeof(n));\n");
                    fprintf(outfile,"\t\tindex += sizeof(n);\n\n");
                    fprintf(outfile,"\t}\n");
                }
            }

            encodeStructure(p,ds,outfile,base,1);

            fprintf(outfile,"\nreturn index;\n}\n\n");
        }
    }
    return retval;
}

void encodeStructure(protocol* p,dataStruct* ds,FILE *outfile,char *base,int indent)
{
    // Union processing
    if(ds->isunion)
    {
        int index=0;
        dataType* dt = ds->choice;
        encodeType(p,dt,outfile,base,indent);

        pre_fprintf(indent,outfile,"switch(%s%s)\n",base,dt->name);
        pre_fprintf(indent,outfile,"{\n");
        indent++;
        strcat(base,"u.");

        for (auto dt : ds->dataTypes)
        {
            pre_fprintf(indent,outfile,"case %d:\n",index);
            pre_fprintf(indent,outfile,"{\n");
            indent++;
            scprint(2, "premod=%d star=%d type=%s postmod = %d size = %d name = %s\n",dt->premods,dt->star,dt->type==SC_STRUCT?dt->typeName:typeStrs[dt->type],dt->postmods,dt->size,dt->name);

            optionalCheckStart("p",dt,ds,&indent,outfile);

            if(dt->premods & SC_LISTOF)
                encodeListOf(p,dt,outfile,base,indent);
            else if(dt->premods & SC_ARRAYOF)
                encodeArrayOf(p,dt,outfile,base,indent);
            else
                encodeType(p,dt,outfile,base,indent);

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
        pre_fprintf(indent,outfile,"/* Encode %s structure */\n",ds->name);
        for (auto dt : ds->dataTypes)
        {
            scprint(2, "premod=%d star=%d type=%s postmod = %d size = %d name = %s\n",dt->premods,dt->star,dt->type==SC_STRUCT?dt->typeName:typeStrs[dt->type],dt->postmods,dt->size,dt->name);

            optionalCheckStart("p",dt,ds,&indent,outfile);

            if(dt->premods & SC_LISTOF)
                encodeListOf(p,dt,outfile,base,indent);
            else if(dt->premods & SC_ARRAYOF)
                encodeArrayOf(p,dt,outfile,base,indent);
            else
                encodeType(p,dt,outfile,base,indent);

            optionalCheckEnd(dt,ds,&indent,outfile);
        }
    }
}


void encodeType(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
{
    switch(dt->type)
    {
    case SC_CHAR:
        encodeChar(p,dt,outfile,base,indent);
        break;
    case SC_RAW:
        encodeRaw(p,dt,outfile,base,indent);
        break;
    case SC_SRAW:
        encodeSraw(p,dt,outfile,base,indent);
        break;
    case SC_SHORT:
        encodeShort(p,dt,outfile,base,indent);
        break;
    case SC_LONG:
        encodeLong(p,dt,outfile,base,indent);
        break;
    case SC_FLOAT:
        encodeFloat(p,dt,outfile,base,indent);
        break;
    case SC_DOUBLE:
        encodeDouble(p,dt,outfile,base,indent);
        break;
    case SC_STRUCT:
        encodeStruct(p,dt,outfile,base,indent);
        break;
    }
}
void encodeListOf(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
{
    dataType tdt;
    memcpy(&tdt,dt,sizeof(dataType));
    const char* typeName = typeNameOf(*dt);

    // Set count of list
    pre_fprintf(indent++,outfile,"{\n");
    pre_fprintf(indent,outfile,"// Encode count of list\n");
    pre_fprintf(indent,outfile,"uint32_t n = %s%s.count;\n",base,dt->name);
    pre_fprintf(indent,outfile,"n = htonl(n);\n",base,dt->name);
    pre_fprintf(indent,outfile,"if( (index + int(sizeof(n))) > maxbuflen)\n");
    pre_fprintf(indent,outfile,"{\n");
    pre_fprintf(indent,outfile,"  gDecode_Error_Message=\"%s%s\";\n",base,dt->name);
    pre_fprintf(indent,outfile,"  return BUFFER_OVERFLOW;\n");
    pre_fprintf(indent,outfile,"}\n");
    pre_fprintf(indent,outfile,"memcpy(&data[index],&n,sizeof(n));\n");
    pre_fprintf(indent,outfile,"index += sizeof(n);\n\n");

    //Loop
    pre_fprintf(indent,outfile,"/* Extract list data */\n");
    pre_fprintf(indent,outfile,"for (ListNode* it = %s%s.head; it != 0; it = it->next) {\n",base,dt->name);
    pre_fprintf(indent,outfile,"  %s* x = (%s*)(it->data);\n\n", typeName, typeName);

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
        sprintf(tdt.name,"(x))");
    else
        sprintf(tdt.name,"((%s*) x))", typeName);

    encodeType(p,&tdt,outfile,nbase,indent+1);

    pre_fprintf(indent,outfile,"}\n");
    pre_fprintf(--indent,outfile,"}\n");
}
void encodeArrayOf(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
{
    dataType tdt;
    memcpy(&tdt,dt,sizeof(dataType));

    // Set size of array
    pre_fprintf(indent++,outfile,"{\n");
    pre_fprintf(indent,outfile,"unsigned long arrayindex=0;\n");
    pre_fprintf(indent,outfile,"unsigned long arraysize=0;\n");
    pre_fprintf(indent,outfile,"%s *tmp%d=NULL;\n\n",dt->type==SC_STRUCT ? dt->typeName:typeStrs[dt->type],count);
    pre_fprintf(indent,outfile,"/* Extract size of array */\n");
    pre_fprintf(indent,outfile,"arraysize=SizeDynamicArray(&(%s%s));\n",base,dt->name);
    pre_fprintf(indent,outfile,"if((index+int(sizeof(long))) > maxbuflen)\n");
    pre_fprintf(indent,outfile,"{\n");
    pre_fprintf(indent,outfile,"  gDecode_Error_Message=\"%s%s\";\n",base,dt->name);
    pre_fprintf(indent,outfile,"  return BUFFER_OVERFLOW;\n");
    pre_fprintf(indent,outfile,"}\n");
    pre_fprintf(indent,outfile,"arrayindex=htonl(arraysize);\n");
    pre_fprintf(indent,outfile,"memcpy(&data[index],&arrayindex,sizeof(long));\n");
    pre_fprintf(indent,outfile,"index+=sizeof(long);\n\n");

    //Loop
    pre_fprintf(indent,outfile,"/* Extract array data */\n");
    pre_fprintf(indent,outfile,"for(arrayindex=0;arrayindex<arraysize;arrayindex++)\n",base,dt->name);
    pre_fprintf(indent,outfile,"{\n");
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
    encodeType(p,&tdt,outfile,nbase,indent+1);

    pre_fprintf(indent,outfile,"}\n");
    pre_fprintf(--indent,outfile,"}\n");
}

void encodeChar(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
{
    if(dt->star && dt->size > 0) {}
    else if(dt->star) {
        pre_fprintf(indent,outfile,"// Encode char * %s\n",dt->name);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"  if(VALIDSTR(%s%s)) {\n",base,dt->name);
        pre_fprintf(indent,outfile,"    const size_t sz = strlen((const char *)%s%s) + 1;\n",base,dt->name);
        pre_fprintf(indent,outfile,"    if ( (index+sz) > maxbuflen) {\n");
        pre_fprintf(indent,outfile,"      gDecode_Error_Message=\"%s%s\";\n",base,dt->name);
        pre_fprintf(indent,outfile,"      return BUFFER_OVERFLOW;\n");
        pre_fprintf(indent,outfile,"    }\n");
        pre_fprintf(indent,outfile,"    memcpy((char *)&data[index],%s%s,sz);\n",base,dt->name);
        pre_fprintf(indent,outfile,"    index += sz;\n\n",dt->name);
        pre_fprintf(indent,outfile,"  }\n");
        pre_fprintf(indent,outfile,"  else {\n");
        pre_fprintf(indent,outfile,"    if ( (index+1) > maxbuflen) {\n");
        pre_fprintf(indent,outfile,"      gDecode_Error_Message=\"%s%s\";\n",base,dt->name);
        pre_fprintf(indent,outfile,"      return BUFFER_OVERFLOW;\n");
        pre_fprintf(indent,outfile,"    }\n");
        pre_fprintf(indent,outfile,"    data[index++]='\\0';\n");
        pre_fprintf(indent,outfile,"  }\n");
        pre_fprintf(indent,outfile,"}\n");
    }
    else if(dt->size > 0) {
        pre_fprintf(indent,outfile,"// Encode char array[%d] %s\n",dt->size,dt->name);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"  const size_t sz = strlen((const char *)%s%s) + 1;\n",base,dt->name);
        pre_fprintf(indent,outfile,"  if ( (index + sz) > maxbuflen) {\n");
        pre_fprintf(indent,outfile,"    gDecode_Error_Message=\"%s%s\";\n",base,dt->name);
        pre_fprintf(indent,outfile,"    return BUFFER_OVERFLOW;\n");
        pre_fprintf(indent,outfile,"  }\n");
        pre_fprintf(indent,outfile,"  memcpy((char *)&data[index],%s%s,sz);\n",base,dt->name);
        pre_fprintf(indent,outfile,"  index += sz;\n");
        pre_fprintf(indent,outfile,"}\n");
    }
    else
    {
        pre_fprintf(indent,outfile,"// Encode char %s *\n",dt->name);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"  if( (index + 1) > maxbuflen) {\n",dt->name);
        pre_fprintf(indent,outfile,"    gDecode_Error_Message=\"%s%s\";\n",base,dt->name);
        pre_fprintf(indent,outfile,"    return BUFFER_OVERFLOW;\n");
        pre_fprintf(indent,outfile,"  }\n");
        pre_fprintf(indent,outfile,"  data[index++]=%s%s;\n\n",base,dt->name);
        pre_fprintf(indent,outfile,"}\n");
    }
}
void encodeSraw(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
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
        pre_fprintf(indent,outfile,"/* Encode sraw %s */\n",dt->name);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"  uint16_t n = %s%s.size;\n",base,dt->name);
        pre_fprintf(indent,outfile,"  if ((index + sizeof(n) + %s%s.size) > maxbuflen) {\n",base,dt->name);
        pre_fprintf(indent,outfile,"    gDecode_Error_Message=\"%s%s\";\n",
                base,dt->name);
        pre_fprintf(indent,outfile,"    return BUFFER_OVERFLOW;\n");
        pre_fprintf(indent,outfile,"  }\n");
        pre_fprintf(indent,outfile,"  memcpy(&data[index+sizeof(n)],%s%s.value,n);\n",base,dt->name);
        pre_fprintf(indent,outfile,"  n = htons(n);\n");
        pre_fprintf(indent,outfile,"  memcpy(&data[index], &n, sizeof(n));\n");
        pre_fprintf(indent,outfile,"  index+=sizeof(n) + %s%s.size;\n",base,dt->name);
        pre_fprintf(indent,outfile,"}\n\n");
    }
}
void encodeRaw(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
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
        pre_fprintf(indent,outfile,"/* Encode raw %s */\n",dt->name);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"  uint32_t n = %s%s.size;\n",base,dt->name);
        pre_fprintf(indent,outfile,"  if ((index + sizeof(n) + %s%s.size) > maxbuflen) {\n",base,dt->name);
        pre_fprintf(indent,outfile,"    gDecode_Error_Message=\"%s%s\";\n",
                base,dt->name);
        pre_fprintf(indent,outfile,"    return BUFFER_OVERFLOW;\n");
        pre_fprintf(indent,outfile,"  }\n");
        pre_fprintf(indent,outfile,"  if (n > 0) memcpy(&data[index+sizeof(n)],%s%s.value,n);\n",base,dt->name);
        pre_fprintf(indent,outfile,"  n = htonl(n);\n");
        pre_fprintf(indent,outfile,"  memcpy(&data[index], &n, sizeof(n));\n");
        pre_fprintf(indent,outfile,"  index += sizeof(n) + %s%s.size;\n", base, dt->name);
        pre_fprintf(indent,outfile,"}\n\n");
    }
}

void encodeShort(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
{
    if(dt->star && dt->size > 0)
    {
    }
    else if(dt->star)
    {
    }
    else if(dt->size > 0)
    {
        pre_fprintf(indent,outfile,"// Encode short[%d] %s\n",dt->size,dt->name);
        pre_fprintf(indent,outfile,"for (int i=0;i < %d; ++i)\n",dt->size);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"  int16_t n = htons(%s%s[i]);\n",base,dt->name);
        pre_fprintf(indent,outfile,"  if ((index + sizeof(n)) > maxbuflen) {\n");
        pre_fprintf(indent,outfile,"    gDecode_Error_Message=\"%s%s\";\n",
                base,dt->name);
        pre_fprintf(indent,outfile,"    return BUFFER_OVERFLOW;\n");
        pre_fprintf(indent,outfile,"  }\n");
        pre_fprintf(indent,outfile,"  memcpy(&data[index],&n,sizeof(n));\n");
        pre_fprintf(indent,outfile,"  index += sizeof(n);\n");
        pre_fprintf(indent,outfile,"}\n");
    }
    else
    {
        pre_fprintf(indent,outfile,"// Encode short %s\n",dt->name);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"  int16_t n = htons(%s%s);\n",base,dt->name);
        pre_fprintf(indent,outfile,"  if ((index + sizeof(n)) > maxbuflen) {\n");
        pre_fprintf(indent,outfile,"    gDecode_Error_Message=\"%s%s\";\n",
                base,dt->name);
        pre_fprintf(indent,outfile,"    return BUFFER_OVERFLOW;\n");
        pre_fprintf(indent,outfile,"  }\n");
        pre_fprintf(indent,outfile,"  memcpy(&data[index],&n,sizeof(n));\n");
        pre_fprintf(indent,outfile,"  index += sizeof(n);\n");
        pre_fprintf(indent,outfile,"}\n");
    }
}
void encodeLong(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
{
    if(dt->star && dt->size > 0)
    {
    }
    else if(dt->star)
    {
    }
    else if(dt->size > 0)
    {
        pre_fprintf(indent,outfile,"// Encode long[%d] %s\n",dt->size,dt->name);
        pre_fprintf(indent,outfile,"for (int i=0;i < %d; ++i)\n",dt->size);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"  int32_t n = htonl(%s%s[i]);\n",base,dt->name);
        pre_fprintf(indent,outfile,"  if ((index + sizeof(n)) > maxbuflen) {\n");
        pre_fprintf(indent,outfile,"    gDecode_Error_Message=\"%s%s\";\n",
                base,dt->name);
        pre_fprintf(indent,outfile,"    return BUFFER_OVERFLOW;\n");
        pre_fprintf(indent,outfile,"  }\n");
        pre_fprintf(indent,outfile,"  memcpy(&data[index],&n,sizeof(n));\n");
        pre_fprintf(indent,outfile,"  index += sizeof(n);\n");
        pre_fprintf(indent,outfile,"}\n");
    }
    else
    {
        pre_fprintf(indent,outfile,"// Encode long %s\n",dt->name);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"  int32_t n = htonl(%s%s);\n",base,dt->name);
        pre_fprintf(indent,outfile,"  if ((index + sizeof(n)) > maxbuflen) {\n");
        pre_fprintf(indent,outfile,"    gDecode_Error_Message=\"%s%s\";\n",
                base,dt->name);
        pre_fprintf(indent,outfile,"    return BUFFER_OVERFLOW;\n");
        pre_fprintf(indent,outfile,"  }\n");
        pre_fprintf(indent,outfile,"  memcpy(&data[index],&n,sizeof(n));\n");
        pre_fprintf(indent,outfile,"  index += sizeof(n);\n");
        pre_fprintf(indent,outfile,"}\n");
    }

}
void encodeFloat(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
{
    if(dt->star && dt->size > 0)
    {
    }
    else if(dt->star)
    {
    }
    else if(dt->size > 0)
    {
        pre_fprintf(indent,outfile,"// Encode float[%d] %s\n",dt->size,dt->name);
        pre_fprintf(indent,outfile,"for(int i = 0; i < %d; ++i)\n",dt->size);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"  float n;\n");
        pre_fprintf(indent,outfile,"  copy_float(&n, &(%s%s[i]));\n",base,dt->name);
        pre_fprintf(indent,outfile,"  if ((index + sizeof(n)) > maxbuflen) {\n");
        pre_fprintf(indent,outfile,"    gDecode_Error_Message=\"%s%s\";\n",
                base,dt->name);
        pre_fprintf(indent,outfile,"    return BUFFER_OVERFLOW;\n");
        pre_fprintf(indent,outfile,"  }\n");
        pre_fprintf(indent,outfile,"  memcpy(&data[index], &n, sizeof(n));\n");
        pre_fprintf(indent,outfile,"  index += sizeof(n);\n");
        pre_fprintf(indent,outfile,"}\n");
    }
    else
    {
        pre_fprintf(indent,outfile,"// Encode float %s\n",dt->name);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"  float n;\n");
        pre_fprintf(indent,outfile,"  copy_float(&n, &(%s%s));\n",base,dt->name);
        pre_fprintf(indent,outfile,"  if ((index + sizeof(n)) > maxbuflen) {\n");
        pre_fprintf(indent,outfile,"    gDecode_Error_Message=\"%s%s\";\n",
                base,dt->name);
        pre_fprintf(indent,outfile,"    return BUFFER_OVERFLOW;\n");
        pre_fprintf(indent,outfile,"  }\n");
        pre_fprintf(indent,outfile,"  memcpy(&data[index], &n, sizeof(n));\n");
        pre_fprintf(indent,outfile,"  index += sizeof(n);\n");
        pre_fprintf(indent,outfile,"}\n");
    }

}
void encodeDouble(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
{
    if(dt->star && dt->size > 0)
    {
    }
    else if(dt->star)
    {
    }
    else if(dt->size > 0)
    {
        pre_fprintf(indent,outfile,"// Encode double[%d] %s\n",dt->size,dt->name);
        pre_fprintf(indent,outfile,"for(int i = 0; i < %d; ++i)\n",dt->size);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"  double n;\n");
        pre_fprintf(indent,outfile,"  copy_double(&n, &(%s%s[i]));\n",base,dt->name);
        pre_fprintf(indent,outfile,"  const size_t tlen = index + sizeof(n);\n");
        pre_fprintf(indent,outfile,"  if (tlen > maxbuflen) {\n");
        pre_fprintf(indent,outfile,"    gDecode_Error_Message=\"%s%s\";\n",
                base,dt->name);
        pre_fprintf(indent,outfile,"    return BUFFER_OVERFLOW;\n");
        pre_fprintf(indent,outfile,"  }\n");
        pre_fprintf(indent,outfile,"  memcpy(&data[index], &n, sizeof(n));\n");
        pre_fprintf(indent,outfile,"  index += sizeof(n);\n");
        pre_fprintf(indent,outfile,"}\n");
    }
    else
    {
        pre_fprintf(indent,outfile,"// Encode double %s\n",dt->name);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"  double n;\n");
        pre_fprintf(indent,outfile,"  copy_double(&n, &(%s%s));\n",base,dt->name);
        pre_fprintf(indent,outfile,"  if ((index + sizeof(n)) > maxbuflen) {\n");
        pre_fprintf(indent,outfile,"    gDecode_Error_Message=\"%s%s\";\n",
                base,dt->name);
        pre_fprintf(indent,outfile,"    return BUFFER_OVERFLOW;\n");
        pre_fprintf(indent,outfile,"  }\n");
        pre_fprintf(indent,outfile,"  memcpy(&data[index], &n, sizeof(n));\n");
        pre_fprintf(indent,outfile,"  index += sizeof(n);\n");
        pre_fprintf(indent,outfile,"}\n");
    }

}
void encodeStruct(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
{
    if(dt->star && dt->size > 0)
    {
    }
    else if(dt->star)
    {
        pre_fprintf(indent,outfile,"// Encode structure %s of type %s\n",dt->name,dt->typeName);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"  const int sz = encode_%s_Message(%s%s, &data[index], maxbuflen-index);\n", dt->typeName,base,dt->name);
        pre_fprintf(indent,outfile,"  if (sz < 0)\n");
        pre_fprintf(indent,outfile,"    return sz;\n");
        pre_fprintf(indent,outfile,"  index += sz;\n");
        pre_fprintf(indent,outfile,"  if(index>maxbuflen)\n");
        pre_fprintf(indent,outfile,"    return BUFFER_OVERFLOW;\n");
        pre_fprintf(indent,outfile,"}\n");
    }
    else if(dt->size > 0)
    {
        pre_fprintf(indent,outfile,"// Encode structure[%d] of type %s\n",dt->size,dt->typeName);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"  for(int i = 0; i < %d; ++i) {\n",dt->size);
        pre_fprintf(indent,outfile,"    const int sz = encode_%s_Message(&%s%s[i],&data[index],maxbuflen-index);\n",dt->typeName,base,dt->name);
        pre_fprintf(indent,outfile,"    if (sz < 0)\n");
        pre_fprintf(indent,outfile,"      return sz;\n");
        pre_fprintf(indent,outfile,"    index += sz;\n");
        pre_fprintf(indent,outfile,"    if (index > maxbuflen)\n");
        pre_fprintf(indent,outfile,"      return BUFFER_OVERFLOW;\n");
        pre_fprintf(indent,outfile,"  }\n");
        pre_fprintf(indent,outfile,"}\n");
    }
    else
    {
        pre_fprintf(indent,outfile,"// Encode structure %s of type %s\n",dt->name,dt->typeName);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"  const int sz = encode_%s_Message(&%s%s,&data[index],maxbuflen-index);\n", dt->typeName,base,dt->name);
        pre_fprintf(indent,outfile,"  if (sz < 0)\n");
        pre_fprintf(indent,outfile,"    return sz;\n");
        pre_fprintf(indent,outfile,"  index += sz;\n\n");
        pre_fprintf(indent,outfile,"  if (index>maxbuflen)\n");
        pre_fprintf(indent,outfile,"    return BUFFER_OVERFLOW;\n");
        pre_fprintf(indent,outfile,"}\n");
    }
}
