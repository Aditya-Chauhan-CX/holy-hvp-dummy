#include "structCompiler.h"

void decodeType(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void decodeStruct(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void decodeLong(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void decodeShort(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void decodeRaw(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void decodeSraw(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void decodeChar(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void decodeListOf(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void decodeArrayOf(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void decodeFloat(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void decodeDouble(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);


static
const char* typeNameOf(const dataType& dt) {
    if (dt.type == SC_STRUCT)
        return dt.typeName;
    return typeStrs[dt.type];
}


int writeDecodeRoutine(protocol* p,FILE *outfile)
{
    int retval=true;
    char base[2048];

    for (auto ds : p->dataStructs) {
        if(ds->externStruct==0)
        {
            sprintf(base,"p->");

            fprintf(outfile,
                "int decode_%s_Message(%s* p, unsigned char* data)\n"
                "{\n"
                " int index = 0;\n\n",
                ds->name,
                ds->name);

            fprintf(outfile," if (p == 0) return 0;\n\n");

            if(ds->versionCheck && gVersion > 0.0)
            {
                fprintf(outfile," if (gSCVersionTmp_%s > 0.0 && gSCVersion_%s > 0.0) {\n", gName, gName);
                fprintf(outfile,"  float v;\n");
                fprintf(outfile,"  copy_float(&v, &data[index]);\n");
                fprintf(outfile,"  index += sizeof(v);\n");
                fprintf(outfile,"  if (v != gSCVersion_%s) return INCOMPATIBLE_VERSIONS;\n",gName);
                fprintf(outfile," }");
            }

            if(ds->optionalCount > 0)
            {
                fprintf(outfile,"\t/* Extract presence */\n");

                if(ds->optionalCount <= 8)
                {
                    fprintf(outfile,"\tp->_presence_=data[index++];\n\n");
                }
                else if(ds->optionalCount <= 16)
                {
                    fprintf(outfile," {\n");
                    fprintf(outfile,"   int16_t n;\n");
                    fprintf(outfile,"   memcpy(&n, &data[index], sizeof(n));\n");
                    fprintf(outfile,"   p->_presence = ntohs(n);\n");
                    fprintf(outfile,"   index += sizeof(n);\n");
                    fprintf(outfile," }\n");
                }
                else if(ds->optionalCount <= 32)
                {
                    fprintf(outfile," {\n");
                    fprintf(outfile,"   int32_t n;\n");
                    fprintf(outfile,"   memcpy(&n, &data[index], sizeof(n));\n");
                    fprintf(outfile,"   p->_presence = ntohl(n);\n");
                    fprintf(outfile,"   index += sizeof(n);\n");
                    fprintf(outfile," }\n");
                }
                else if(ds->optionalCount <= 64)
                {
                    fprintf(outfile," {\n");
                    fprintf(outfile,"   int64_t n;\n");
                    fprintf(outfile,"   copy_double(&n, &data[index]);\n");
                    fprintf(outfile,"   p->_presence = n;\n");
                    fprintf(outfile,"   index += sizeof(n);\n");
                    fprintf(outfile," }\n");
                }
            }

            decodeStructure(p,ds,outfile,base,1);

            fprintf(outfile," return index;\n}\n");
        }
    }
    return retval;
}

void decodeStructure(protocol* p,dataStruct* ds,FILE *outfile,char *base,int indent)
{
    // Union processing
    if(ds->isunion)
    {
        int index=0;
        dataType* dt = ds->choice;
        decodeType(p,dt,outfile,base,indent);

        pre_fprintf(indent,outfile,"switch(%s%s) {\n",base,dt->name);
        indent++;
        strcat(base,"u.");

        for (auto dt : ds->dataTypes) {
            pre_fprintf(indent,outfile,"case %d: {\n",index);
            indent++;
            scprint(2, "premod=%d star=%d type=%s postmod = %d size = %d name = %s\n",
                dt->premods,dt->star,
                typeNameOf(*dt),
                dt->postmods, dt->size, dt->name);

            optionalCheckStart("p", dt, ds, &indent, outfile);

            if (dt->premods & SC_LISTOF)
                decodeListOf(p, dt, outfile, base, indent);
            else if(dt->premods & SC_ARRAYOF)
                decodeArrayOf(p, dt, outfile, base, indent);
            else
                decodeType(p, dt, outfile, base, indent);

            optionalCheckEnd(dt, ds, &indent, outfile);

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
        pre_fprintf(indent,outfile,"// Decode %s structure\n",ds->name);
        for (auto dt : ds->dataTypes)
        {
            scprint(2, "premod=%d star=%d type=%s postmod = %d size = %d name = %s\n",dt->premods,dt->star,typeNameOf(*dt),dt->postmods,dt->size,dt->name);

            optionalCheckStart("p",dt,ds,&indent,outfile);

            if(dt->premods & SC_LISTOF)
                decodeListOf(p,dt,outfile,base,indent);
            else if(dt->premods & SC_ARRAYOF)
                decodeArrayOf(p,dt,outfile,base,indent);
            else
                decodeType(p,dt,outfile,base,indent);

            optionalCheckEnd(dt,ds,&indent,outfile);
        }
    }
}

void decodeType(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
{
    switch(dt->type)
    {
    case SC_CHAR:   decodeChar  (p, dt, outfile, base, indent); break;
    case SC_RAW:    decodeRaw   (p, dt, outfile, base, indent); break;
    case SC_SRAW:   decodeSraw  (p, dt, outfile, base, indent); break;
    case SC_SHORT:  decodeShort (p, dt, outfile, base, indent); break;
    case SC_LONG:   decodeLong  (p, dt, outfile, base, indent); break;
    case SC_FLOAT:  decodeFloat (p, dt, outfile, base, indent); break;
    case SC_DOUBLE: decodeDouble(p, dt, outfile, base, indent); break;
    case SC_STRUCT: decodeStruct(p, dt, outfile, base, indent); break;
    }
}

void decodeListOf(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
{
    dataType tdt;
    memcpy(&tdt, dt, sizeof(dataType));
    const char* const typeName = typeNameOf(*dt);

    // Get count of list
    pre_fprintf(indent,outfile,"// Extract ListOf %s   %s%s\n",
            typeName, base, dt->name);
    pre_fprintf(indent,outfile,"{\n");
    pre_fprintf(indent,outfile,"  // Extract size\n");
    pre_fprintf(indent,outfile,"  int32_t n_x = 0;\n");
    pre_fprintf(indent,outfile,"  memcpy(&n_x, &data[index], sizeof(n_x));\n");
    pre_fprintf(indent,outfile,"  n_x = ntohl(n_x);\n");
    pre_fprintf(indent,outfile,"  index += sizeof(n_x);\n\n");

    //Loop
    pre_fprintf(indent,outfile,"  // Extract elements\n");
    pre_fprintf(indent,outfile,"  for (int i = 0; i < n_x; ++i)\n");
    pre_fprintf(indent,outfile,"  {\n");
    pre_fprintf(indent,outfile,"    %s* x = (%s*)calloc(%d, sizeof(%s));\n",
            typeName, typeName,
            dt->size > 0 ? dt->size : 1,
            typeName);

    tdt.premods ^= SC_LISTOF;
    char nbase[100];

    switch (tdt.type)
    {
    case SC_STRUCT:
    case SC_RAW:
    case SC_FLOAT:
    case SC_DOUBLE:
    case SC_SHORT:
    case SC_LONG:
    case SC_CHAR:
        if (tdt.size == 0 && !tdt.star)
            strcpy(nbase,"(*x)");
        else
            strcpy(nbase,"x");
        break;
    }
    if (tdt.type==SC_CHAR && (tdt.size > 0 || tdt.star))
        sprintf(tdt.name,"x");
    else
        sprintf(tdt.name,"x");

    if (tdt.size > 0 || tdt.star) {
        sprintf(tdt.name,"x");
    }
    else
        sprintf(tdt.name,"(*x)");
    strcpy(nbase,"");

    decodeType(p,&tdt,outfile,nbase,indent+1);

    pre_fprintf(indent,outfile,"    AddLinkedList(&(%s%s), x);\n",
            base, dt->name);
    pre_fprintf(indent,outfile,"  }\n");
    pre_fprintf(indent,outfile,"}\n");
}

void decodeArrayOf(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
{
    dataType tdt = *dt;
    const char* typeName = typeNameOf(*dt);

    // Get size of array
    ++indent;
    pre_fprintf(indent,outfile,"{\n");
    //Initialise
    pre_fprintf(indent,outfile,"  InitDynamicArray(&(%s%s), sizeof(%s), 0);\n",
            base, dt->name, typeName);
    pre_fprintf(indent,outfile,"  %s* x = (%s*)calloc(%d,sizeof(%s));\n\n",
            typeName, typeName, dt->size > 0 ? dt->size : 1, typeName);

    //Size
    pre_fprintf(indent,outfile,"  // Extract size of array\n");
    pre_fprintf(indent,outfile,"  uint16_t n_x;\n");
    pre_fprintf(indent,outfile,"  memcpy(&n_x, &data[index], sizeof(n_x));\n");
    pre_fprintf(indent,outfile,"  int n_x = ntohs(n_x);\n");
    pre_fprintf(indent,outfile,"  index += sizeof(n_x);\n\n");

    //Loop
    pre_fprintf(indent,outfile,"  // Extract array data\n");
    pre_fprintf(indent,outfile,"  for (int i = 0; i < n_x; ++i) {\n");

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

    sprintf(tdt.name, "((%s*) x))", typeName);
    decodeType(p,&tdt,outfile,nbase,indent+1);

    pre_fprintf(indent,outfile,"    AddDynamicArray(&(%s%s), 1, x);\n",
            base, dt->name);
    pre_fprintf(indent,outfile,"}\n");
    pre_fprintf(indent,outfile,"FREE(x);\n");
    pre_fprintf(indent,outfile,"}\n");
    --indent;
}


void decodeChar(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
{
    if (dt->star && dt->size > 0)
    {
        pre_fprintf(indent,outfile,"// Extract char *%s[%d] */\n",
                dt->name,dt->size,dt->name);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"  int16_t sz = 0;\n");
        pre_fprintf(indent,outfile,"  memcpy(&sz, &data[index], sizeof(sz));\n");

        pre_fprintf(indent,outfile,"  index += sizeof(sz);\n");
        pre_fprintf(indent,outfile,"  %s%s=(char *[%d])calloc(%d,sizeof(char *[%d]));\n",
                base,dt->name,dt->size,dt->size,dt->size);
        pre_fprintf(indent,outfile,"};\n");

    }
    else if (dt->star)
    {
        pre_fprintf(indent,outfile,"// Extract char * %s\n",dt->name);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"  int sz = strlen((const char*)&data[index])+1;\n");
        pre_fprintf(indent,outfile,"  %s%s = (char*)malloc(sz);\n",base,dt->name);
        pre_fprintf(indent,outfile,"  if (%s%s == 0) {\n", base,dt->name);
        pre_fprintf(indent,outfile,"    gDecode_Error_Message=\"%s%s\";\n",
                base,dt->name);
        pre_fprintf(indent,outfile,"    return MALLOC_FAILED;\n");
        pre_fprintf(indent,outfile,"  }\n");
        pre_fprintf(indent,outfile,"  memcpy(%s%s, &data[index], sz);\n",
                base,dt->name);
        pre_fprintf(indent,outfile,"  index += sz;\n\n");
        pre_fprintf(indent,outfile,"};\n");
    }
    else if (dt->size > 0)
    {
        pre_fprintf(indent,outfile,"// Extract char array[%d] %s\n",
                dt->size, dt->name);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"  int sz = strlen((const char*)&data[index])+1;\n");
        pre_fprintf(indent,outfile,"  if (sz > %d) {\n", dt->size);
        pre_fprintf(indent,outfile,"    gDecode_Error_Message=\"%s%s\";\n",
                base,dt->name);
        pre_fprintf(indent,outfile,"    return BUFFER_OVERFLOW;\n");
        pre_fprintf(indent,outfile,"  }\n");
        pre_fprintf(indent,outfile,"  memcpy(%s%s, &data[index], sz);\n",
                base,dt->name);
        pre_fprintf(indent,outfile,"  index += sz;\n\n");
        pre_fprintf(indent,outfile,"};\n");
    }
    else
    {
        pre_fprintf(indent,outfile,"// Extract char %s\n",dt->name);
        pre_fprintf(indent,outfile,"%s%s = data[index++];\n\n",base,dt->name);
    }
}


void decodeSraw(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
{
    if(dt->star && dt->size > 0) { }
    else if(dt->star) { }
    else if(dt->size > 0) { }
    else {
        pre_fprintf(indent,outfile,"// Extract Sraw %s\n",dt->name);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"  // size %s\n",dt->name);
        pre_fprintf(indent,outfile,"  uint16_t sz;\n");
        pre_fprintf(indent,outfile,"  memcpy(&sz, &data[index], sizeof(sz));\n");
        pre_fprintf(indent,outfile,"  sz = ntohs(sz);\n");
        pre_fprintf(indent,outfile,"  %s%s.size = sz;\n", base,dt->name);
        pre_fprintf(indent,outfile,"  index += sizeof(sz);\n\n");

        pre_fprintf(indent,outfile,"  // value %s */\n",dt->name);
        pre_fprintf(indent,outfile,"  if(sz > 0) {\n");
        pre_fprintf(indent,outfile,"    %s%s.value=(unsigned char*)calloc(1, sz);\n",
                base,dt->name,base,dt->name);
        pre_fprintf(indent,outfile,"    if (%s%s.value == 0) {\n", base,dt->name);
        pre_fprintf(indent,outfile,"      gDecode_Error_Message=\"%s%s\";\n",
                base,dt->name);
        pre_fprintf(indent,outfile,"      return MALLOC_FAILED;\n");
        pre_fprintf(indent,outfile,"    }\n");

        pre_fprintf(indent,outfile,"    memcpy((%s%s.value), &data[index], sz);\n",
                base,dt->name);
        pre_fprintf(indent,outfile,"  }\n");
        pre_fprintf(indent,outfile,"  else {\n");
        pre_fprintf(indent,outfile,"    %s%s.value = 0;\n",base,dt->name);
        pre_fprintf(indent,outfile,"  }\n");
        pre_fprintf(indent,outfile,"  index += sz;\n");
        pre_fprintf(indent,outfile,"}\n");
    }
}


void decodeRaw(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
{
    if (dt->star && dt->size > 0) {}
    else if (dt->star) {}
    else if (dt->size > 0) {}
    else {
        pre_fprintf(indent,outfile,"// Extract Raw %s\n",dt->name);
        pre_fprintf(indent,outfile,"{\n");

        pre_fprintf(indent,outfile,"  uint32_t sz;\n");
        pre_fprintf(indent,outfile,"  memcpy(&sz, &data[index], sizeof(sz));\n");
        pre_fprintf(indent,outfile,"  sz = ntohl(sz);\n");
        pre_fprintf(indent,outfile,"  %s%s.size = sz;\n", base,dt->name);
        pre_fprintf(indent,outfile,"  index += sizeof(sz);\n\n");

        pre_fprintf(indent,outfile,"/* Extract raw *%s */\n",dt->name);
        pre_fprintf(indent,outfile,"  if(sz > 0) {\n");
        pre_fprintf(indent,outfile,"    %s%s.value=(unsigned char*)calloc(1, sz);\n",
                base,dt->name,base,dt->name);
        pre_fprintf(indent,outfile,"    if (%s%s.value == 0) {\n", base,dt->name);
        pre_fprintf(indent,outfile,"      gDecode_Error_Message=\"%s%s\";\n",
                base,dt->name);
        pre_fprintf(indent,outfile,"      return MALLOC_FAILED;\n");
        pre_fprintf(indent,outfile,"    }\n");

        pre_fprintf(indent,outfile,"    memcpy((%s%s.value), &data[index], sz);\n",
                base,dt->name);
        pre_fprintf(indent,outfile,"  }\n");
        pre_fprintf(indent,outfile,"  else {\n");
        pre_fprintf(indent,outfile,"    %s%s.value = 0;\n",base,dt->name);
        pre_fprintf(indent,outfile,"  }\n");
        pre_fprintf(indent,outfile,"  index += sz;\n");
        pre_fprintf(indent,outfile,"}\n");
    }
}


void decodeShort(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
{
    if (dt->star && dt->size > 0) {}
    else if (dt->star) {}
    else if (dt->size > 0) {
        pre_fprintf(indent,outfile,"// Extract short[%d] %s */\n",dt->size,dt->name);

        pre_fprintf(indent,outfile,"for (int i = 0; i < %d; ++i) {\n", dt->size);
        pre_fprintf(indent,outfile,"  uint16_t n;\n");
        pre_fprintf(indent,outfile,"  memcpy(&n, &data[index], sizeof(n));\n");
        pre_fprintf(indent,outfile,"  n = ntohs(n);\n");
        pre_fprintf(indent,outfile,"  %s%s[i] = n;\n",base,dt->name,base,dt->name);
        pre_fprintf(indent,outfile,"  index += sizeof(n);\n");
        pre_fprintf(indent,outfile,"}\n");
    }
    else
    {
        pre_fprintf(indent,outfile,"// Extract short %s */\n",dt->name);

        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"  uint16_t n;\n");
        pre_fprintf(indent,outfile,"  memcpy(&n, &data[index], sizeof(n));\n");
        pre_fprintf(indent,outfile,"  n = ntohs(n);\n");
        pre_fprintf(indent,outfile,"  %s%s = n;\n",base,dt->name,base,dt->name);
        pre_fprintf(indent,outfile,"  index += sizeof(n);\n");
        pre_fprintf(indent,outfile,"}\n");
    }
}

void decodeLong(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
{
    if (dt->star && dt->size > 0) {}
    else if (dt->star) {}
    else if (dt->size > 0) {
        pre_fprintf(indent,outfile,"// Extract long[%d] %s */\n",dt->size,dt->name);

        pre_fprintf(indent,outfile,"for (int i = 0; i < %d; ++i) {\n", dt->size);
        pre_fprintf(indent,outfile,"  uint32_t n;\n");
        pre_fprintf(indent,outfile,"  memcpy(&n, &data[index], sizeof(n));\n");
        pre_fprintf(indent,outfile,"  n = ntohl(n);\n");
        pre_fprintf(indent,outfile,"  %s%s[i] = int32_t(n);\n",base,dt->name,base,dt->name);
        pre_fprintf(indent,outfile,"  index += sizeof(n);\n");
        pre_fprintf(indent,outfile,"}\n");
    }
    else
    {
        pre_fprintf(indent,outfile,"// Extract long %s */\n",dt->name);

        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"  uint32_t n;\n");
        pre_fprintf(indent,outfile,"  memcpy(&n, &data[index], sizeof(n));\n");
        pre_fprintf(indent,outfile,"  n = ntohl(n);\n");
        pre_fprintf(indent,outfile,"  %s%s = int32_t(n);\n",base,dt->name,base,dt->name);
        pre_fprintf(indent,outfile,"  index += sizeof(n);\n");
        pre_fprintf(indent,outfile,"}\n");
    }
}

void decodeFloat(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
{
    if(dt->star && dt->size > 0) {}
    else if(dt->star) {}
    else if(dt->size > 0) {
        pre_fprintf(indent,outfile,"// Extract float[%d] %s\n",dt->size,dt->name);
        pre_fprintf(indent,outfile,"for (int i = 0; i < %d; ++i) {\n",dt->size);
        pre_fprintf(indent,outfile,"  copy_float(&(%s%s[i]),&data[index]);\n",
                base,dt->name);
        pre_fprintf(indent,outfile,"  index += sizeof(int32_t);\n\n");
        pre_fprintf(indent,outfile,"}\n");
    }
    else
    {
        pre_fprintf(indent,outfile,"// Extract float %s\n",dt->name);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"  copy_float(&(%s%s),&data[index]);\n",
                base,dt->name);
        pre_fprintf(indent,outfile,"  index += sizeof(int32_t);\n\n");
        pre_fprintf(indent,outfile,"}\n");
    }
}

void decodeDouble(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
{
    if(dt->star && dt->size > 0) {}
    else if(dt->star) {}
    else if(dt->size > 0) {
        pre_fprintf(indent,outfile,"// Extract double[%d] %s\n",dt->size,dt->name);
        pre_fprintf(indent,outfile,"for (int i = 0; i < %d; ++i) {\n",dt->size);
        pre_fprintf(indent,outfile,"  copy_double(&(%s%s[i]),&data[index]);\n",
                base,dt->name);
        pre_fprintf(indent,outfile,"  index += sizeof(int64_t);\n\n");
        pre_fprintf(indent,outfile,"}\n");
    }
    else
    {
        pre_fprintf(indent,outfile,"// Extract double %s\n",dt->name);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"  copy_double(&(%s%s),&data[index]);\n",
                base,dt->name);
        pre_fprintf(indent,outfile,"  index += sizeof(int64_t);\n\n");
        pre_fprintf(indent,outfile,"}\n");
    }
}

void decodeStruct(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
{
    if (dt->star && dt->size > 0) {}
    else if (dt->star) {
        pre_fprintf(indent,outfile,"// Extract structure %s of type %s\n",
                dt->name,dt->typeName);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"  %s%s=(%s*)calloc(1,sizeof(%s));\n",
                base, dt->name, dt->typeName, dt->typeName);
        pre_fprintf(indent,outfile,"  const int slen = decode_%s_Message(%s%s, &data[index]);\n",
                dt->typeName, base, dt->name);
        pre_fprintf(indent,outfile,"  if (slen < 0)\n");
        pre_fprintf(indent,outfile,"    return slen;\n");
        pre_fprintf(indent,outfile,"  index += slen;\n");
        pre_fprintf(indent,outfile,"}\n");
    }
    else if (dt->size > 0) {
        pre_fprintf(indent,outfile,"// Extract structure[%d] of type %s\n",
                dt->size,dt->typeName);
        pre_fprintf(indent,outfile,"for (int i = 0; i < %d; ++i) {\n",dt->size);
        pre_fprintf(indent,outfile,"  const int slen = decode_%s_Message(&%s%s[i], &data[index]);\n",
                dt->typeName, base, dt->name);
        pre_fprintf(indent,outfile,"  if (slen < 0)\n");
        pre_fprintf(indent,outfile,"    return slen;\n");
        pre_fprintf(indent,outfile,"  index += slen;\n");
        pre_fprintf(indent,outfile,"}\n");
    }
    else
    {
        pre_fprintf(indent,outfile,"// Extract structure %s of type %s*\n",
                dt->name,dt->typeName);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"  const int slen = decode_%s_Message(&%s%s, &data[index]);\n",
                dt->typeName, base, dt->name);
        pre_fprintf(indent,outfile,"  if (slen < 0)\n");
        pre_fprintf(indent,outfile,"    return slen;\n");
        pre_fprintf(indent,outfile,"  index += slen;\n");
        pre_fprintf(indent,outfile,"}\n");
    }
}
