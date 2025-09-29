#include "structCompiler.h"

void freeType(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void freeStruct(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void freeRaw(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void freeChar(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void freeListOf(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void freeArrayOf(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void freeStructure(protocol* p,dataStruct* ds,FILE *outfile,char *base,int indent);

int writeFreeRoutine(protocol* p,FILE *outfile)
{

    for (auto ds : p->dataStructs)
    {
        if(ds->externStruct==0)
        {
            char base[2048];
            sprintf(base,"p->");

            fprintf(outfile,"int free_%s_Message(%s *p)\n{\n",ds->name,ds->name);
            fprintf(outfile,"\tif (p == 0) return -1;\n\n");

            freeStructure(p,ds,outfile,base,1);

            fprintf(outfile,"\nreturn 0;\n}\n");
        }
    }
    return true;
}

void freeStructure(protocol* p,dataStruct* ds,FILE *outfile,char *base,int indent)
{
    // Union processing
    if(ds->isunion)
    {
        int index=0;
        dataType* dt = ds->choice;
        freeType(p,dt,outfile,base,indent);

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
                freeListOf(p,dt,outfile,base,indent);
            else if(dt->premods & SC_ARRAYOF)
                freeArrayOf(p,dt,outfile,base,indent);
            else
                freeType(p,dt,outfile,base,indent);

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
        pre_fprintf(indent,outfile,"/* Free %s structure */\n",ds->name);
        for (auto dt : ds->dataTypes)
        {
            scprint(2, "premod=%d star=%d type=%s postmod = %d size = %d name = %s\n",dt->premods,dt->star,dt->type==SC_STRUCT?dt->typeName:typeStrs[dt->type],dt->postmods,dt->size,dt->name);

            optionalCheckStart("p",dt,ds,&indent,outfile);

            if(dt->premods & SC_LISTOF)
                freeListOf(p,dt,outfile,base,indent);
            else if(dt->premods & SC_ARRAYOF)
                freeArrayOf(p,dt,outfile,base,indent);
            else
                freeType(p,dt,outfile,base,indent);

            optionalCheckEnd(dt,ds,&indent,outfile);

        }
    }
}
void freeType(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
{
    switch(dt->type)
    {
        case SC_CHAR:
            freeChar(p,dt,outfile,base,indent);
        break;
        case SC_RAW:
            freeRaw(p,dt,outfile,base,indent);
        break;
        case SC_STRUCT:
            freeStruct(p,dt,outfile,base,indent);
        break;
    }
}
void freeListOf(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
{
    dataType tdt;
    memcpy(&tdt,dt,sizeof(dataType));
    // Get count of list
    pre_fprintf(indent,outfile,"for (ListNode* listTmp=%s%s.tail;listTmp!=NULL;)\n",base,dt->name);
    pre_fprintf(indent++,outfile,"{\n");
    pre_fprintf(indent,outfile,"ListNode* oldNode;\n");
    pre_fprintf(indent,outfile,"%s *tmp=(%s *)listTmp->data;\n",dt->type==SC_STRUCT ? dt->typeName:typeStrs[dt->type],dt->type==SC_STRUCT ? dt->typeName:typeStrs[dt->type]);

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

    //sprintf(tdt.name,"((%s *)tmp))",dt->type==SC_STRUCT ? dt->typeName:typeStrs[dt->type]);
    sprintf(tdt.name,"tmp)");
    freeType(p,&tdt,outfile,nbase,indent);

    pre_fprintf(indent,outfile,"FREE(tmp);\n");
    pre_fprintf(indent,outfile,"oldNode=listTmp;\n");
    pre_fprintf(indent,outfile,"listTmp=listTmp->previous;\n");
    pre_fprintf(indent,outfile,"FREE(oldNode);\n");
    pre_fprintf(--indent,outfile,"}\n");
}
void freeArrayOf(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
{
    dataType tdt;

    memcpy(&tdt,dt,sizeof(dataType));

    pre_fprintf(indent,outfile,"{\n");
    pre_fprintf(indent,outfile,"  const int n = SizeDynamicArray(&%s%s);\n",base,dt->name);
    pre_fprintf(indent,outfile,"  for (int i=0; i<n; ++i)\n");
    pre_fprintf(indent++,outfile,"{\n");
    pre_fprintf(indent,outfile,"%s *tmp=(%s *)ElemDynamicArray(&%s%s,i);\n",dt->type==SC_STRUCT ? dt->typeName:typeStrs[dt->type],dt->type==SC_STRUCT ? dt->typeName:typeStrs[dt->type],base,dt->name);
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

    sprintf(tdt.name,"tmp)");
    freeType(p,&tdt,outfile,nbase,indent);
    pre_fprintf(--indent,outfile,"}\n");
    pre_fprintf(indent,outfile,"  WipeDynamicArray(&%s%s);\n",base,dt->name);
    pre_fprintf(indent,outfile,"}\n");
}

void freeChar(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
{
    if(dt->star && dt->size > 0)
    {
    }
    else if(dt->star)
    {
        pre_fprintf(indent,outfile,"/* Free char * %s */\n",dt->name);
        pre_fprintf(indent,outfile,"if(%s%s)\n",base,dt->name);
        pre_fprintf(indent,outfile,"\tFREE(%s%s);\n",base,dt->name);
    }
}
void freeRaw(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
{
    if(dt->star && dt->size > 0)
    {
    }
    else if(dt->size > 0)
    {
    }
    else if(dt->star)
    {
    //  pre_fprintf(indent,outfile,"if(%s%s)\n",base,dt->name);
    //  pre_fprintf(indent,outfile,"\tFREE(%s%s);\n",base,dt->name);
    }
    else
    {
        pre_fprintf(indent,outfile,"if(%s%s.value)\n",base,dt->name);
        pre_fprintf(indent,outfile,"\tFREE(%s%s.value);\n",base,dt->name);
    }
}
void freeStruct(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
{
    if(dt->size > 0)
    {
        pre_fprintf(indent,outfile,"/* Free structure[%d] of type %s */\n",dt->size,dt->typeName);
        pre_fprintf(indent,outfile,"for (int i = 0; i < %d; ++i)\n",dt->size);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"   const int error = free_%s_Message(&%s%s[i]);\n",dt->typeName,base,dt->name);
        pre_fprintf(indent,outfile,"   if (error != 0) return error;\n",dt->typeName,base,dt->name);
        pre_fprintf(indent,outfile,"}\n");
    }
    else if(dt->star)
    {
        pre_fprintf(indent,outfile,"/* F rree structure %s of type %s*/\n",dt->name,dt->typeName);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"  const int error = free_%s_Message(%s%s);\n",dt->typeName,base,dt->name);
        pre_fprintf(indent,outfile,"  if (error != 0) return error;\n");
        pre_fprintf(indent,outfile,"}\n");
    }
    else
    {
        pre_fprintf(indent,outfile,"/* Free structure %s of type %s*/\n",dt->name,dt->typeName);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"  const int error = free_%s_Message(&%s%s);\n",dt->typeName,base,dt->name);
        pre_fprintf(indent,outfile,"  if (error != 0) return error;\n");
        pre_fprintf(indent,outfile,"}\n");
    }
}
