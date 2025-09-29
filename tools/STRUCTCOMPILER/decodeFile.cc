#include "structCompiler.h"

static int count=-1;

void decodeFileType(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void decodeFileStruct(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void decodeFileLong(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void decodeFileShort(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void decodeFileRaw(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void decodeFileChar(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void decodeFileListOf(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void decodeFileArrayOf(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void decodeFileFloat(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void decodeFileDouble(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);

int writeDecodeFileRoutine(protocol* p,FILE *outfile)
{
    int retval=true;
    char base[2048];

    for (auto ds : p->dataStructs) {
        if(ds->externStruct==0)
        {
            sprintf(base,"p->");

            fprintf(outfile,"int decode_%s_File(%s *p,int data)\n{\n\tint index=0,tlen=0,addonindex=0,error=0;\n\tunsigned long tulong;\n\tshort tshort;\n\n",ds->name,ds->name);

            if(ds->versionCheck && gVersion > 0.0)
            {
                fprintf(outfile,"float tfloat=0.0,tfloat2;\n\n\tif(gSCVersionTmp_%s > 0.0 && gSCVersion_%s > 0.0)\n\t",gName,gName);
                fprintf(outfile,"{\t\t/* Decode Version Float */\n");
                fprintf(outfile,"\t\tif((error=ReadReady(data))<=0 || (error=read(data,&tfloat2,sizeof(float)))!=sizeof(float))\n\t\t\treturn error;\n");
                fprintf(outfile,"\t\tcopy_float(&tfloat,(char *)&tfloat2);\n");
                fprintf(outfile,"\t\tindex+=sizeof(float);\n\n");
                fprintf(outfile,"\t\tif(tfloat!=gSCVersion_%s)\n\t\t\treturn INCOMPATIBLE_VERSIONS;\n\t}\n",gName);
            }

            decodeFileStructure(p,ds,outfile,base,1);

            fprintf(outfile,"\nreturn index;\n}\n");
        }
    }
    return retval;
}

void decodeFileStructure(protocol* p,dataStruct* ds,FILE *outfile,char *base,int indent)
{
    // Union processing
    if(ds->isunion)
    {
        int index=0;
        dataType* dt = ds->choice;
        decodeFileType(p,dt,outfile,base,indent);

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
            if(dt->premods & SC_LISTOF)
                decodeFileListOf(p,dt,outfile,base,indent);
            else if(dt->premods & SC_ARRAYOF)
                decodeFileArrayOf(p,dt,outfile,base,indent);
            else
                decodeFileType(p,dt,outfile,base,indent);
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
        pre_fprintf(indent,outfile,"/* Decode %s structure */\n",ds->name);
        for (auto dt : ds->dataTypes)
        {
            scprint(2, "premod=%d star=%d type=%s postmod = %d size = %d name = %s\n",dt->premods,dt->star,dt->type==SC_STRUCT?dt->typeName:typeStrs[dt->type],dt->postmods,dt->size,dt->name);
            if(dt->premods & SC_LISTOF)
                decodeFileListOf(p,dt,outfile,base,indent);
            else if(dt->premods & SC_ARRAYOF)
                decodeFileArrayOf(p,dt,outfile,base,indent);
            else
                decodeFileType(p,dt,outfile,base,indent);
        }
    }
}
void decodeFileType(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
{
    switch(dt->type)
    {
        case SC_CHAR:
            decodeFileChar(p,dt,outfile,base,indent);
        break;
        case SC_RAW:
            decodeFileRaw(p,dt,outfile,base,indent);
        break;
        case SC_SHORT:
            decodeFileShort(p,dt,outfile,base,indent);
        break;
        case SC_LONG:
            decodeFileLong(p,dt,outfile,base,indent);
        break;
        case SC_FLOAT:
            decodeFileFloat(p,dt,outfile,base,indent);
        break;
        case SC_DOUBLE:
            decodeFileDouble(p,dt,outfile,base,indent);
        break;
        case SC_STRUCT:
            decodeFileStruct(p,dt,outfile,base,indent);
        break;
    }
}
void decodeFileListOf(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
{
    dataType tdt;
    int sc=0;
    memcpy(&tdt,dt,sizeof(dataType));
    count++;
    // Get count of list
    pre_fprintf(indent++,outfile,"{\n");
    pre_fprintf(indent,outfile,"void *tmp%d=NULL;\n\n",count);
    pre_fprintf(indent,outfile,"long listindex=0;\n");
    pre_fprintf(indent,outfile,"/* Extract count of list */\n");
    pre_fprintf(indent,outfile,"if((error=ReadReady(data))<=0 || (error=read(data,&tlong,sizeof(long)))!=sizeof(long))\n\t\treturn error;\n");
    pre_fprintf(indent,outfile,"listindex=ntohs(tlong);\n");
    pre_fprintf(indent,outfile,"index+=sizeof(long);\n\n");

    //Loop
    pre_fprintf(indent,outfile,"/* Extract count of list */\n");
    pre_fprintf(indent,outfile,"while(listindex > 0)\n");
    pre_fprintf(indent,outfile,"{\n");
    pre_fprintf(indent,outfile,"\tlistindex--;\n");
    pre_fprintf(indent,outfile,"\ttmp%d=CALLOC(%d,sizeof(%s));\n",count,dt->size > 0 ? dt->size : 1,dt->type==SC_STRUCT ? dt->typeName:typeStrs[dt->type]);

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
    decodeFileType(p,&tdt,outfile,nbase,indent+1);

    pre_fprintf(indent,outfile,"\tAddLinkedList(&(%s%s),tmp%d);\n",base,dt->name,sc);
    pre_fprintf(indent,outfile,"}\n");
    pre_fprintf(--indent,outfile,"}\n");
}
void decodeFileArrayOf(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
{
    dataType tdt;
    int sc=0;
    memcpy(&tdt,dt,sizeof(dataType));
    count++;
    // Get size of array
    pre_fprintf(indent++,outfile,"{\n");
    pre_fprintf(indent,outfile,"long arrayindex=0;\n");
    pre_fprintf(indent,outfile,"long arraysize=0;\n");
    pre_fprintf(indent,outfile,"void *tmp%d=NULL;\n\n",count);

    //Initialise
    pre_fprintf(indent,outfile,"InitDynamicArray(&(%s%s),sizeof(%s),arraysize);\n",base,dt->name,dt->type==SC_STRUCT ? dt->typeName:typeStrs[dt->type]);
    pre_fprintf(indent,outfile,"tmp%d=CALLOC(%d,sizeof(%s));\n\n",count,dt->size > 0 ? dt->size : 1,dt->type==SC_STRUCT ? dt->typeName:typeStrs[dt->type]);

    //Size
    pre_fprintf(indent,outfile,"/* Extract size of array */\n");
    pre_fprintf(indent,outfile,"if((error=ReadReady(data))<=0 || (error=read(data,&tshort,sizeof(short)))!=sizeof(short))\n\t\treturn error;\n");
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
    decodeFileType(p,&tdt,outfile,nbase,indent+1);

    pre_fprintf(indent,outfile,"\tAddDynamicArray(&(%s%s),1,tmp%d);\n",base,dt->name,sc);
    pre_fprintf(indent,outfile,"}\n");
    pre_fprintf(indent,outfile,"FREE(tmp%d);\n",count);
    pre_fprintf(--indent,outfile,"}\n");
}

void decodeFileChar(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
{
    if(dt->star && dt->size > 0)
    {
        pre_fprintf(indent,outfile,"/* Extract char *%s[%d] */\n",dt->name,dt->size,dt->name);
        pre_fprintf(indent,outfile,"if((error=ReadReady(data))<=0 || (error=read(data,&tshort,sizeof(short)))!=sizeof(short))\n\t\treturn error;\n");
        pre_fprintf(indent,outfile,"index+=sizeof(short);\n");
        pre_fprintf(indent,outfile,"%s%s=(char *[%d])CALLOC(%d,sizeof(char *[%d]));\n",base,dt->name,dt->size,dt->size,dt->size);
    }
    else if(dt->star)
    {
        pre_fprintf(indent,outfile,"/* Extract char * %s */\n",dt->name);
        pre_fprintf(indent,outfile,"if((%s%s=STRDUP((const char *)&data[index]))==NULL)\n",base,dt->name);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"\tgDecode_Error_Message=\"%s%s\";\n",base,dt->name);
        pre_fprintf(indent,outfile,"\treturn MALLOC_FAILED;\n");
        pre_fprintf(indent,outfile,"}\n");
        pre_fprintf(indent,outfile,"index+=strlen((char *)&data[index])+1;\n\n");
    }
    else if(dt->size > 0)
    {
        pre_fprintf(indent,outfile,"/* Extract char array[%d] %s */\n",dt->size,dt->name);
        pre_fprintf(indent,outfile,"if((error=ReadReady(data))<=0 || (error=read(data,%s%s,%d))!=%d)\n\t\treturn error;\n",base,dt->name,dt->size,dt->size);
        pre_fprintf(indent,outfile,"index+=tlen;\n\n");
    }
    else
    {
        pre_fprintf(indent,outfile,"/* Extract char %s */\n",dt->name);
        pre_fprintf(indent,outfile,"if((error=ReadReady(data))<=0 || (error=read(data,%s%s,1))!=1)\n\t\treturn error;\n",base,dt->name);
        pre_fprintf(indent,outfile,"index++;\n\n");
    }
}
void decodeFileRaw(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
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
        pre_fprintf(indent,outfile,"/* Extract unsigned long %sSize */\n",dt->name);
        pre_fprintf(indent,outfile,"if((error=ReadReady(data))<=0 || (error=read(data,&(%s%s.size),sizeof(long)))!=sizeof(long))\n\treturn error;\n",base,dt->name);
        pre_fprintf(indent,outfile,"%s%s.size=ntohl(%s%s.size);\n",base,dt->name,base,dt->name);
        pre_fprintf(indent,outfile,"index+=sizeof(long);\n\n");

        pre_fprintf(indent,outfile,"/* Extract raw *%s */\n",dt->name);
        pre_fprintf(indent,outfile,"tulong=%s%s.size;\n",base,dt->name);
        pre_fprintf(indent,outfile,"%s%s.value=(unsigned char *)CALLOC(1,%s%s.size);\n",base,dt->name,base,dt->name);
        pre_fprintf(indent,outfile,"if((error=ReadReady(data))<=0 || (error=read(data,&(%s%s.value),tulong))!=tulong)\n\treturn error;\n",base,dt->name);
        pre_fprintf(indent,outfile,"index+=tulong;\n\n");
    }
}
void decodeFileShort(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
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
        pre_fprintf(indent,outfile,"for(tshort=0;tshort < %d;tshort++)\n",dt->size);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"\tif((error=ReadReady(data))<=0 || (error=read(data,&(%s%s),sizeof(short)))!=sizeof(short))\n\t\t\treturn error;\n",base,dt->name);
        pre_fprintf(indent,outfile,"\t%s%s[tshort]=ntohs(%s%s[tshort]);\n",base,dt->name,base,dt->name);
        pre_fprintf(indent,outfile,"\tindex+=sizeof(short);\n\n");
        pre_fprintf(indent,outfile,"}\n");
    }
    else
    {
        pre_fprintf(indent,outfile,"/* Extract short %s */\n",dt->name);
        pre_fprintf(indent,outfile,"if((error=ReadReady(data))<=0 || (error=read(data,&(%s%s),sizeof(short)))!=sizeof(short))\n\t\treturn error;\n",base,dt->name);
        pre_fprintf(indent,outfile,"%s%s=ntohs(%s%s);\n",base,dt->name,base,dt->name);
        pre_fprintf(indent,outfile,"index+=sizeof(short);\n\n");
    }
}
void decodeFileLong(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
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
        pre_fprintf(indent,outfile,"for(tshort=0;tshort < %d;tshort++)\n",dt->size);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"\tif((error=ReadReady(data))<=0 || (error=read(data,&(%s%s),sizeof(long)))!=sizeof(long))\n\t\t\treturn error;\n",base,dt->name);
        pre_fprintf(indent,outfile,"\t%s%s[tshort]=ntohl(%s%s[tshort]);\n",base,dt->name,base,dt->name);
        pre_fprintf(indent,outfile,"\tindex+=sizeof(long);\n\n");
        pre_fprintf(indent,outfile,"}\n");
    }
    else
    {
        pre_fprintf(indent,outfile,"/* Extract long %s */\n",dt->name);
        pre_fprintf(indent,outfile,"if((error=ReadReady(data))<=0 || (error=read(data,&(%s%s),sizeof(long)))!=sizeof(long))\n\t\treturn error;\n",base,dt->name);
        pre_fprintf(indent,outfile,"%s%s=ntohl(%s%s);\n",base,dt->name,base,dt->name);
        pre_fprintf(indent,outfile,"index+=sizeof(long);\n\n");
    }
}
void decodeFileFloat(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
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
        pre_fprintf(indent,outfile,"for(tshort=0;tshort < %d;tshort++)\n",dt->size);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"\tcopy_float_file(&(%s%s[tshort]),data);\n",base,dt->name);
        pre_fprintf(indent,outfile,"\tindex+=sizeof(float);\n\n");
        pre_fprintf(indent,outfile,"}\n");
    }
    else
    {
        pre_fprintf(indent,outfile,"/* Extract float %s */\n",dt->name);
        pre_fprintf(indent,outfile,"copy_float_file(&(%s%s),data);\n",base,dt->name);
        pre_fprintf(indent,outfile,"index+=sizeof(float);\n\n");
    }
}
void decodeFileDouble(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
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
        pre_fprintf(indent,outfile,"for(tshort=0;tshort < %d;tshort++)\n",dt->size);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"\tcopy_double(&(%s%s[tshort]),&data[index]);\n",base,dt->name);
        pre_fprintf(indent,outfile,"\tindex+=sizeof(double);\n\n");
        pre_fprintf(indent,outfile,"}\n");
    }
    else
    {
        pre_fprintf(indent,outfile,"/* Extract double %s */\n",dt->name);
        pre_fprintf(indent,outfile,"copy_double(&(%s%s),&data[index]);\n",base,dt->name);
        pre_fprintf(indent,outfile,"index+=sizeof(double);\n\n");
    }
}
void decodeFileStruct(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
{
    if(dt->star && dt->size > 0)
    {
    }
    else if(dt->star)
    {
    }
    else if(dt->size > 0)
    {
        pre_fprintf(indent,outfile,"/* Extract structure[%d] of type %s */\n",dt->size,dt->typeName);
        pre_fprintf(indent,outfile,"for(tshort=0;tshort < %d;tshort++)\n",dt->size);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"\tif((addonindex=decode_%s_File(&%s%s[tshort],&data[index])) < 0)\n",dt->typeName,base,dt->name);
        pre_fprintf(indent,outfile,"\t\treturn addonindex;\n");
        pre_fprintf(indent,outfile,"\telse\n");
        pre_fprintf(indent,outfile,"\t\tindex+=addonindex;\n");
        pre_fprintf(indent,outfile,"}\n");
    }
    else
    {
        pre_fprintf(indent,outfile,"/* Extract structure %s of type %s*/\n",dt->name,dt->typeName);
        pre_fprintf(indent,outfile,"if((addonindex=decode_%s_File(&%s%s,&data[index])) < 0)\n",dt->typeName,base,dt->name);
        pre_fprintf(indent,outfile,"\treturn addonindex;\n");
        pre_fprintf(indent,outfile,"else\n");
        pre_fprintf(indent,outfile,"\tindex+=addonindex;\n");
    }
}
