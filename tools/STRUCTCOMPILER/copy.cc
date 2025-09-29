#include "structCompiler.h"

static unsigned int count = 0;

void copyType(protocol* p,dataType* dt,FILE *outfile,char *base,int indent,char *sourceStr);
void copyStruct(protocol* p,dataType* dt,FILE *outfile,char *base,int indent,char *sourceStr);
void copyLong(protocol* p,dataType* dt,FILE *outfile,char *base,int indent,char *sourceStr);
void copyShort(protocol* p,dataType* dt,FILE *outfile,char *base,int indent,char *sourceStr);
void copyRaw(protocol* p,dataType* dt,FILE *outfile,char *base,int indent,char *sourceStr);
void copySraw(protocol* p,dataType* dt,FILE *outfile,char *base,int indent,char *sourceStr);
void copyChar(protocol* p,dataType* dt,FILE *outfile,char *base,int indent,char *sourceStr);
void copyListOf(protocol* p,dataType* dt,FILE *outfile,char *base,int indent,char *sourceStr);
void copyArrayOf(protocol* p,dataType* dt,FILE *outfile,char *base,int indent,char *sourceStr);
void copyFloat(protocol* p,dataType* dt,FILE *outfile,char *base,int indent,char *sourceStr);
void copyDouble(protocol* p,dataType* dt,FILE *outfile,char *base,int indent,char *sourceStr);
void copyStructure(protocol* p,dataStruct* ds,FILE *outfile,char *base,int indent);

int writeCopyRoutine(protocol* p,FILE *outfile)
{
    int retval=true;
    char base[2048];

    for (auto ds : p->dataStructs)
    {
        if(ds->externStruct==0)
        {
            sprintf(base,"dest->");
            fprintf(outfile,"int copy_%s_Message(%s *dest,const %s *source)\n{\n\n",ds->name,ds->name,ds->name);
            fprintf(outfile,"\tif(!dest || !source ) return 0;\n\n");
            if(ds->optionalCount >0)
                fprintf(outfile,"\tdest->_presence_=source->_presence_;\n\n");

            copyStructure(p,ds,outfile,base,1);

            fprintf(outfile,"\nreturn 1;\n}\n\n");
        }
    }
    return retval;
}

void copyStructure(protocol* p,dataStruct* ds,FILE *outfile,char *base,int indent)
{
    char ss[512];
    // Union processing
    if(ds->isunion)
    {
        int index=0;
        dataType* dt = ds->choice;
        sprintf(ss,"source->%s",dt->name);
        copyType(p,dt,outfile,base,indent,ss);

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
            sprintf(ss,"source->u.%s",dt->name);

            optionalCheckStart("source",dt,ds,&indent,outfile);

            if(dt->premods & SC_LISTOF)
                copyListOf(p,dt,outfile,base,indent,ss);
            else if(dt->premods & SC_ARRAYOF)
                copyArrayOf(p,dt,outfile,base,indent,ss);
            else
                copyType(p,dt,outfile,base,indent,ss);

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
        pre_fprintf(indent,outfile,"/* Copy %s structure */\n",ds->name);
        for (auto dt : ds->dataTypes)
        {
            scprint(2, "premod=%d star=%d type=%s postmod = %d size = %d name = %s\n",dt->premods,dt->star,dt->type==SC_STRUCT?dt->typeName:typeStrs[dt->type],dt->postmods,dt->size,dt->name);
            sprintf(ss,"source->%s",dt->name);

            optionalCheckStart("source",dt,ds,&indent,outfile);

            if(dt->premods & SC_LISTOF)
                copyListOf(p,dt,outfile,base,indent,ss);
            else if(dt->premods & SC_ARRAYOF)
                copyArrayOf(p,dt,outfile,base,indent,ss);
            else
                copyType(p,dt,outfile,base,indent,ss);

            optionalCheckEnd(dt,ds,&indent,outfile);
        }
    }
}
void copyType(protocol* p,dataType* dt,FILE *outfile,char *base,int indent,char *sourceStr)
{
    switch(dt->type)
    {
        case SC_CHAR:
            copyChar(p,dt,outfile,base,indent,sourceStr);
        break;
        case SC_RAW:
            copyRaw(p,dt,outfile,base,indent,sourceStr);
        break;
        case SC_SRAW:
            copySraw(p,dt,outfile,base,indent,sourceStr);
        break;
        case SC_SHORT:
            copyShort(p,dt,outfile,base,indent,sourceStr);
        break;
        case SC_LONG:
            copyLong(p,dt,outfile,base,indent,sourceStr);
        break;
        case SC_FLOAT:
            copyFloat(p,dt,outfile,base,indent,sourceStr);
        break;
        case SC_DOUBLE:
            copyDouble(p,dt,outfile,base,indent,sourceStr);
        break;
        case SC_STRUCT:
            copyStruct(p,dt,outfile,base,indent,sourceStr);
        break;
    }
}
void copyListOf(protocol* p,dataType* dt,FILE *outfile,char *base,int indent,char *sourceStr)
{
    dataType tdt;
    char ss[128];

    const char* dt_typeName = dt->type==SC_STRUCT ? dt->typeName:typeStrs[dt->type];

    memcpy(&tdt,dt,sizeof(dataType));

    // Get count of list
    pre_fprintf(indent++,outfile,"{\n");
    //Loop
    pre_fprintf(indent,outfile,"/* Copy count of list */\n");
    pre_fprintf(indent,outfile,"for (const ListNode* it = %s.head; it != 0; it = it->next)\n",sourceStr);
    pre_fprintf(indent,outfile,"{\n");
    pre_fprintf(indent,outfile,"\tconst %s* obj = static_cast<%s*>(it->data);\n", dt_typeName, dt_typeName);
    pre_fprintf(indent,outfile,"\t%s* copy_of_obj = static_cast<%s*>(calloc(%d,sizeof(%s)));\n", dt_typeName, dt_typeName, dt->size > 0 ? dt->size : 1, dt_typeName);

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
    if(tdt.type==SC_CHAR &&  tdt.star)
           sprintf(tdt.name,"(copy_of_obj))");
    else
        sprintf(tdt.name,"(copy_of_obj))");

    sprintf(ss,"%sobj)",nbase);
    copyType(p,&tdt,outfile,nbase,indent+1,ss);

    pre_fprintf(indent,outfile,"AddLinkedList(&(%s%s), copy_of_obj);\n",base,dt->name);
    pre_fprintf(indent,outfile,"}\n");
    pre_fprintf(--indent,outfile,"}\n");
}

void copyArrayOf(protocol* p,dataType* dt,FILE *outfile,char *base,int indent,char *sourceStr)
{
    char ss[128];
    dataType tdt;
    int sc=0;
    memcpy(&tdt,dt,sizeof(dataType));
    count++;
    // Get size of array
    pre_fprintf(indent++,outfile,"{\n");
    pre_fprintf(indent,outfile,"unsigned long arrayindex=0;\n");
    pre_fprintf(indent,outfile,"unsigned long arraysize=0;\n\n");

    pre_fprintf(indent,outfile,"void *tmp%d=NULL;\n",count);
    pre_fprintf(indent,outfile,"void *tmp%d=NULL;\n\n",count+1);

    //Initialise
    pre_fprintf(indent,outfile,"arraysize=SizeDynamicArray(&(%s));\n",sourceStr);
    pre_fprintf(indent,outfile,"InitDynamicArray(&(%s%s),sizeof(%s),arraysize);\n",base,dt->name,dt->type==SC_STRUCT ? dt->typeName:typeStrs[dt->type]);
    pre_fprintf(indent,outfile,"tmp%d=CALLOC(%d,sizeof(%s));\n\n",count,dt->size > 0 ? dt->size : 1,dt->type==SC_STRUCT ? dt->typeName:typeStrs[dt->type]);
    //Size

    //Loop
    pre_fprintf(indent,outfile,"/* Copy array data */\n");
    pre_fprintf(indent,outfile,"for(arrayindex=0;arrayindex<arraysize;arrayindex++)\n");
    pre_fprintf(indent,outfile,"{\n");
    pre_fprintf(indent,outfile,"\ttmp%d=ElemDynamicArray(&(%s),arrayindex);\n\n",count+1,sourceStr);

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

    sprintf(tdt.name,"((%s *)tmp%d))",dt->type==SC_STRUCT ? dt->typeName:typeStrs[dt->type],count);
    sc=count;
    sprintf(ss,"%s(%s *)tmp%d)",nbase,dt->type==SC_STRUCT ? dt->typeName:typeStrs[dt->type],count+1);
    copyType(p,&tdt,outfile,nbase,indent+1,ss);

    pre_fprintf(indent,outfile,"\tAddDynamicArray(&(%s%s),1,tmp%d);\n",base,dt->name,sc);
    pre_fprintf(indent,outfile,"\tmemset(tmp%d,0,%d*sizeof(%s));\n",sc,dt->size > 0 ? dt->size : 1,dt->type==SC_STRUCT ? dt->typeName:typeStrs[dt->type]);
    pre_fprintf(indent,outfile,"}\n\n");
    pre_fprintf(indent,outfile,"FREE(tmp%d);\n",count);
    pre_fprintf(--indent,outfile,"}\n");
}

void copyChar(protocol* p,dataType* dt,FILE *outfile,char *base,int indent,char *sourceStr)
{
    if(dt->star && dt->size > 0)
    {
        pre_fprintf(indent,outfile,"/* Copy char *%s[%d] */\n",dt->name,dt->size);
        pre_fprintf(indent,outfile,"strlcpy(%s%s,%s,%d);\n\n",base,dt->name,sourceStr,dt->size);
    }
    else if(dt->star)
    {
        pre_fprintf(indent,outfile,"/* Copy char * %s */\n",dt->name);
        pre_fprintf(indent,outfile,"if(%s)\n",sourceStr);
        pre_fprintf(indent,outfile,"\t%s%s=STRDUP(%s);\n",base,dt->name,sourceStr);
        pre_fprintf(indent,outfile,"else\n");
        pre_fprintf(indent,outfile,"\t%s%s=NULL;\n\n",base,dt->name);
    }
    else if(dt->size > 0)
    {
        pre_fprintf(indent,outfile,"/* Copy char %s[%d] */\n",dt->name,dt->size);
        pre_fprintf(indent,outfile,"strlcpy(%s%s,%s,%d);\n\n",base,dt->name,sourceStr,dt->size);
    }
    else
    {
        pre_fprintf(indent,outfile,"/* Copy char %s */\n",dt->name);
        pre_fprintf(indent,outfile,"%s%s=%s;\n\n",base,dt->name,sourceStr);
    }
}
void copySraw(protocol* p,dataType* dt,FILE *outfile,char *base,int indent,char *sourceStr)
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
        pre_fprintf(indent,outfile,"/* Copy unsigned short %s.size */\n",dt->name);
        pre_fprintf(indent,outfile,"%s%s.size=%s.size;\n",base,dt->name,sourceStr);

        pre_fprintf(indent,outfile,"if(%s%s.size > 0)\n",base,dt->name);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"\t/* Copy raw *%s */\n",dt->name);
        pre_fprintf(indent,outfile,"\t%s%s.value=(unsigned char *)CALLOC(1,%s.size);\n",base,dt->name,sourceStr);
        pre_fprintf(indent,outfile,"\tmemcpy((%s%s.value),%s.value,%s%s.size);\n",base,dt->name,sourceStr,base,dt->name);
        pre_fprintf(indent,outfile,"}\n");
    }
}
void copyRaw(protocol* p,dataType* dt,FILE *outfile,char *base,int indent,char *sourceStr)
{
    if(dt->star && dt->size > 0)
    {
    }
    else if(dt->star)
    {
//  pre_fprintf(indent,outfile,"/* Copy unsigned long %sSize */\n",dt->name);
//  pre_fprintf(indent,outfile,"%s%sSize=%sSize;\n",base,dt->name,sourceStr);
//
//  pre_fprintf(indent,outfile,"if(%s%sSize > 0)\n",base,dt->name);
//  pre_fprintf(indent,outfile,"{\n");
//  pre_fprintf(indent,outfile,"\t/* Copy raw *%s */\n",dt->name);
//  pre_fprintf(indent,outfile,"\t%s%s=(unsigned char *)CALLOC(1,%sSize);\n",base,dt->name,sourceStr);
//  pre_fprintf(indent,outfile,"\tmemcpy((%s%s),%s,%s%sSize);\n",base,dt->name,sourceStr,base,dt->name);
//  pre_fprintf(indent,outfile,"}\n");
    }
    else if(dt->size > 0)
    {
//      pre_fprintf(indent,outfile,"/* Copy raw %s[%d]*/\n",dt->name,dt->size);
//      pre_fprintf(indent,outfile,"memcpy((%s%s),%s,%ld);\n\n",base,dt->name,sourceStr,dt->size);
    }
    else
    {
        pre_fprintf(indent,outfile,"// Copy unsigned long %s.size\n",dt->name);
        pre_fprintf(indent,outfile,"%s%s.size = %s.size;\n",base,dt->name,sourceStr);

        pre_fprintf(indent,outfile,"if(%s%s.size > 0)\n",base,dt->name);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"\t/* Copy raw *%s */\n",dt->name);
        pre_fprintf(indent,outfile,"\t%s%s.value = (unsigned char *)CALLOC(1,%s.size);\n",base,dt->name,sourceStr);
        pre_fprintf(indent,outfile,"\tmemcpy((%s%s.value),%s.value,%s%s.size);\n",base,dt->name,sourceStr,base,dt->name);
        pre_fprintf(indent,outfile,"}\n");
    }
}
void copyShort(protocol* p,dataType* dt,FILE *outfile,char *base,int indent,char *sourceStr)
{
    if(dt->star && dt->size > 0)
    {
    }
    else if(dt->star)
    {
    }
    else if(dt->size > 0)
    {
        pre_fprintf(indent,outfile,"// Copy short %s[%d]\n",dt->name,dt->size);
        pre_fprintf(indent,outfile,"for (int i = 0; i < %d; ++i)\n",dt->size);
        pre_fprintf(indent,outfile,"\t%s%s[i] = %s[i];\n\n",base,dt->name,sourceStr);
    }
    else
    {
        pre_fprintf(indent,outfile,"// Copy short %s\n",dt->name);
        pre_fprintf(indent,outfile,"%s%s = %s;\n\n",base,dt->name,sourceStr);
    }
}
void copyLong(protocol* p,dataType* dt,FILE *outfile,char *base,int indent,char *sourceStr)
{
    if(dt->star && dt->size > 0)
    {
    }
    else if(dt->star)
    {
    }
    else if(dt->size > 0)
    {
        pre_fprintf(indent,outfile,"// Copy long %s[%d]\n",dt->name,dt->size);
        pre_fprintf(indent,outfile,"for(int i = 0; i < %d; ++i)\n",dt->size);
        pre_fprintf(indent,outfile,"\t%s%s[i] = %s[i];\n\n",base,dt->name,sourceStr);
    }
    else
    {
        pre_fprintf(indent,outfile,"// Copy long %s/\n",dt->name);
        pre_fprintf(indent,outfile,"%s%s = %s;\n\n",base,dt->name,sourceStr);
    }
}
void copyFloat(protocol* p,dataType* dt,FILE *outfile,char *base,int indent,char *sourceStr)
{
    if(dt->star && dt->size > 0)
    {
    }
    else if(dt->star)
    {
    }
    else if(dt->size > 0)
    {
        pre_fprintf(indent,outfile,"// Copy float %s[%d]\n",dt->name,dt->size);
        pre_fprintf(indent,outfile,"for (int i = 0; i < %d; ++i)\n",dt->size);
        pre_fprintf(indent,outfile,"\t%s%s[i] = %s[i];\n\n",base,dt->name,sourceStr);
    }
    else
    {
        pre_fprintf(indent,outfile,"// Copy float %s\n",dt->name);
        pre_fprintf(indent,outfile,"%s%s = %s;\n\n",base,dt->name,sourceStr);
    }
}
void copyDouble(protocol* p,dataType* dt,FILE *outfile,char *base,int indent,char *sourceStr)
{
    if(dt->star && dt->size > 0)
    {
    }
    else if(dt->star)
    {
    }
    else if(dt->size > 0)
    {
        pre_fprintf(indent,outfile,"// Copy double %s[%d]\n",dt->name,dt->size);
        pre_fprintf(indent,outfile,"for(int i = 0; i < %d; i++)\n",dt->size);
        pre_fprintf(indent,outfile,"\t%s%s[i]=%s[i];\n\n",base,dt->name,sourceStr);
    }
    else
    {
        pre_fprintf(indent,outfile,"// Copy double %s\n",dt->name);
        pre_fprintf(indent,outfile,"%s%s=%s;\n\n",base,dt->name,sourceStr);
    }
}

void copyStruct(protocol* p,dataType* dt,FILE *outfile,char *base,int indent,char *sourceStr)
{
    if(dt->star && dt->size > 0)
    {
    }
    else if(dt->star)
    {
        pre_fprintf(indent,outfile,"// Copy structure %s of type %s\n",dt->name,dt->typeName);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"   int status = copy_%s_Message(%s%s,%s);\n", dt->typeName,base,dt->name,sourceStr);
        pre_fprintf(indent,outfile,"   if (status <= 0) return status;\n",dt->typeName,base,dt->name,sourceStr);
        pre_fprintf(indent,outfile,"}\n");
    }
    else if(dt->size > 0)
    {
        pre_fprintf(indent,outfile,"// Copy struct %s[%d] of type %s/\n",dt->name,dt->size,dt->typeName);
        pre_fprintf(indent,outfile,"for(int i = 0; i < %d; ++i)\n",dt->size);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"   int status = copy_%s_Message(&%s%s[i],&%s[i]);\n",dt->typeName,base,dt->name,sourceStr);
        pre_fprintf(indent,outfile,"   if (status%s%s[i],&%s[i])) <= 0) return status;\n",dt->typeName,base,dt->name,sourceStr);
        pre_fprintf(indent,outfile,"}\n");
    }
    else
    {
        pre_fprintf(indent,outfile,"// Copy structure %s of type %s\n",dt->name,dt->typeName);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"   int status = copy_%s_Message(&%s%s,&%s);\n",dt->typeName,base,dt->name,sourceStr);
        pre_fprintf(indent,outfile,"   if (status <= 0) return status;\n",dt->typeName,base,dt->name,sourceStr);
        pre_fprintf(indent,outfile,"}\n");
    }
}
