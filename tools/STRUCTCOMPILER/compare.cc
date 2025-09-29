
#include "structCompiler.h"
static int count=-1;

void compareType(protocol* p,dataType* dt,FILE *outfile,char *base,int indent,char *sourceStr);
void compareStruct(protocol* p,dataType* dt,FILE *outfile,char *base,int indent,char *sourceStr);
void compareRaw(protocol* p,dataType* dt,FILE *outfile,char *base,int indent,char *sourceStr);
void compareListOf(protocol* p,dataType* dt,FILE *outfile,char *base,int indent,char *sourceStr);
void compareArrayOf(protocol* p,dataType* dt,FILE *outfile,char *base,int indent,char *sourceStr);
void compareChar(protocol* p,dataType* dt,FILE *outfile,char *base,int indent,char *sourceStr);
void compareStructure(protocol* p,dataStruct* ds,FILE *outfile,char *base,int indent);


void compareNumeric(protocol* p,dataType* dt,FILE *outfile,char *base,int indent,char *sourceStr);



int writeCompareRoutine(protocol* p,FILE *outfile)
{
    int retval=true;
    char base[128];

    for (auto ds :  p->dataStructs) {
        if(ds->externStruct==0)
        {
            sprintf(base,"a->");
            fprintf(outfile,"int compare_%s_Message(const %s *a,const %s *b)\n",ds->name,ds->name,ds->name);
            fprintf(outfile,"{\n");
            fprintf(outfile,"  if ((a==0) && (b==0) ) return 0;\n");
            fprintf(outfile,"  if (a==0) return -1;\n");
            fprintf(outfile,"  if (b==0) return +1;\n");

            if(ds->optionalCount >0)
                fprintf(outfile,"\tif(a->_presence_ != b->_presence_) return -2;\n");

            compareStructure(p,ds,outfile,base,1);

            fprintf(outfile,"  return 0;\n");
            fprintf(outfile,"}\n");
        }
    }
    return retval;
}

void compareStructure(protocol* p,dataStruct* ds,FILE *outfile,char *base,int indent)
{
    char ss[512];
    // Union processing
    if(ds->isunion)
    {
        int index=0;
        dataType* dt = ds->choice;
        sprintf(ss,"b->%s",dt->name);
        compareType(p,dt,outfile,base,indent,ss);

        pre_fprintf(indent,outfile,"switch(%s%s)\n",base,dt->name);
        pre_fprintf(indent,outfile,"{\n");
        indent++;
        strcat(base,"u.");

        for (auto dt : ds->dataTypes) {
            pre_fprintf(indent,outfile,"case %d:\n",index);
            pre_fprintf(indent,outfile,"{\n");
            indent++;
            scprint(2, "premod=%d star=%d type=%s postmod = %d size = %d name = %s\n",dt->premods,dt->star,dt->type==SC_STRUCT?dt->typeName:typeStrs[dt->type],dt->postmods,dt->size,dt->name);
            sprintf(ss,"b->u.%s",dt->name);

            optionalCheckStart("a",dt,ds,&indent,outfile);

            if(dt->premods & SC_LISTOF)
                compareListOf(p,dt,outfile,base,indent,ss);
            else if(dt->premods & SC_ARRAYOF)
                compareArrayOf(p,dt,outfile,base,indent,ss);
            else
                compareType(p,dt,outfile,base,indent,ss);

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
        pre_fprintf(indent,outfile,"/* Compare %s structure */\n",ds->name);
        for (auto dt : ds->dataTypes)
        {
            scprint(2, "premod=%d star=%d type=%s postmod = %d size = %d name = %s\n",dt->premods,dt->star,dt->type==SC_STRUCT?dt->typeName:typeStrs[dt->type],dt->postmods,dt->size,dt->name);
            sprintf(ss,"b->%s",dt->name);

            optionalCheckStart("a",dt,ds,&indent,outfile);

            if(dt->premods & SC_LISTOF)
                compareListOf(p,dt,outfile,base,indent,ss);
            else if(dt->premods & SC_ARRAYOF)
                compareArrayOf(p,dt,outfile,base,indent,ss);
            else
                compareType(p,dt,outfile,base,indent,ss);

            optionalCheckEnd(dt,ds,&indent,outfile);
        }
    }
}
void compareType(protocol* p,dataType* dt,FILE *outfile,char *base,int indent,char *sourceStr)
{
    switch(dt->type)
    {
        case SC_CHAR:
            compareChar(p,dt,outfile,base,indent,sourceStr);
        break;
        case SC_RAW:
            compareRaw(p,dt,outfile,base,indent,sourceStr);
        break;
        case SC_SHORT:
        case SC_LONG:
        case SC_FLOAT:
        case SC_DOUBLE:
            compareNumeric(p,dt,outfile,base,indent,sourceStr);
        break;
        case SC_STRUCT:
            compareStruct(p,dt,outfile,base,indent,sourceStr);
        break;
    }
}
void compareListOf(protocol* p,dataType* dt,FILE *outfile,char *base,int indent,char *sourceStr)
{
    dataType tdt;
    char ss[128];
    memcpy(&tdt,dt,sizeof(dataType));
    count++;
    // Get count of list
    pre_fprintf(indent++,outfile,"{\n");

    //Loop
    pre_fprintf(indent,outfile,"/* Compare count of list */\n");
    pre_fprintf(indent,outfile,"for(const ListNode* a_it=%s.head,*b_it=%s%s.head;a_it!=NULL && b_it !=NULL;a_it=a_it->next,b_it=b_it->next)\n",sourceStr,base,dt->name);
    pre_fprintf(indent,outfile,"{\n");
    pre_fprintf(indent,outfile,"  void* tmp%d=a_it->data;\n\n",count);
    pre_fprintf(indent,outfile,"  void* tmp%d=b_it->data;\n\n",count+1);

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
        sprintf(tdt.name,"(tmp%d))",count);
    else
        sprintf(tdt.name,"((%s *)tmp%d))",tdt.type==SC_STRUCT?dt->typeName:typeStrs[tdt.type],count);

    sprintf(ss,"%s(%s *)tmp%d)",nbase,dt->type==SC_STRUCT ? dt->typeName:typeStrs[dt->type],count+1);
    compareType(p,&tdt,outfile,nbase,indent+1,ss);

    pre_fprintf(indent,outfile,"  }\n");
    pre_fprintf(indent,outfile,"  if (%s.count < %s%s.count) return -1;\n",sourceStr,base,dt->name);
    pre_fprintf(indent,outfile,"  if (%s.count > %s%s.count) return +1;\n",sourceStr,base,dt->name);
    pre_fprintf(indent,outfile,"}\n");
}
void compareArrayOf(protocol* p,dataType* dt,FILE *outfile,char *base,int indent,char *sourceStr)
{
    char ss[128];
    dataType tdt;
    memcpy(&tdt,dt,sizeof(dataType));
    count++;
    // Get size of array
    pre_fprintf(indent++,outfile,"{\n");

    //Initialise
    pre_fprintf(indent,outfile,"  const long arraysize=SizeDynamicArray(&(%s));\n",sourceStr);
    //Size

    //Loop
    pre_fprintf(indent,outfile,"  if(SizeDynamicArray(&(%s))==SizeDynamicArray(&(%s%s)))\n",sourceStr,base,dt->name);
    pre_fprintf(indent++,outfile,"{\n");
    pre_fprintf(indent,outfile,"// Compare array data\n");
    pre_fprintf(indent,outfile,"for (long arrayindex=0;arrayindex<arraysize;arrayindex++)\n");
    pre_fprintf(indent,outfile,"{\n");
    pre_fprintf(indent,outfile,"  void* tmp%d=ElemDynamicArray(&(%s),arrayindex);\n\n",count,sourceStr);
    pre_fprintf(indent,outfile,"  void* mp*%d=ElemDynamicArray(&(%s%s),arrayindex);\n\n",count+1,base,dt->name);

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
    sprintf(ss,"%s(%s *)tmp%d)",nbase,dt->type==SC_STRUCT ? dt->typeName:typeStrs[dt->type],count+1);
    compareType(p,&tdt,outfile,nbase,indent+1,ss);

    pre_fprintf(indent,outfile,"}\n\n");
    pre_fprintf(--indent,outfile,"}\n");
    pre_fprintf(indent,outfile,"else\n");
    pre_fprintf(indent,outfile,"\t return 1;\n");
    pre_fprintf(--indent,outfile,"}\n");
}

void compareChar(protocol* p,dataType* dt,FILE *outfile,char *base,int indent,char *sourceStr)
{
    if(dt->star && dt->size > 0)
    {
        pre_fprintf(indent,outfile,"// Compare char *%s[%d]\n",dt->name,dt->size);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"  const int s = strncmp(%s%s,%s,%d)\n",base,dt->name,sourceStr,dt->size);
        pre_fprintf(indent,outfile,"  if (s != 0) return s;\n");
    }
    else if(dt->star)
    {
        pre_fprintf(indent,outfile,"// Compare char * %s\n",dt->name);
        pre_fprintf(indent,outfile,"if ((%s%s != 0) || (%s != 0)) {\n",base,dt->name,sourceStr);
        pre_fprintf(indent,outfile,"  const int s = strcmp((const char *)%s%s,%s);\n",base,dt->name,sourceStr);
        pre_fprintf(indent,outfile,"  if (s != 0) return s;\n");
        pre_fprintf(indent,outfile,"}\n");
        pre_fprintf(indent,outfile,"else {\n");
        pre_fprintf(indent,outfile,"  if ((%s%s == 0) && (%s != 0)) return -1;\n",base,dt->name,sourceStr);
        pre_fprintf(indent,outfile,"  if ((%s%s != 0) && (%s == 0)) return +1;\n",base,dt->name,sourceStr);
        pre_fprintf(indent,outfile,"}\n");
    }
    else if(dt->size > 0)
    {
        pre_fprintf(indent,outfile,"/* Compare char %s[%d] */\n",dt->name,dt->size);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"  const int s = strncmp(%s%s,%s,%d);\n",base,dt->name,sourceStr,dt->size);
        pre_fprintf(indent,outfile,"  if (s != 0) return s;\n");
        pre_fprintf(indent,outfile,"}\n");
    }
    else
    {
        pre_fprintf(indent,outfile,"/* Compare char %s */\n",dt->name);
        pre_fprintf(indent,outfile,"if (%s%s > %s) return +1;\n",base,dt->name,sourceStr);
        pre_fprintf(indent,outfile,"if (%s%s < %s) return -1;\n",base,dt->name,sourceStr);
    }
}
void compareRaw(protocol* p,dataType* dt,FILE *outfile,char *base,int indent,char *sourceStr)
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
        pre_fprintf(indent,outfile,"/* Compare unsigned long %s.size */\n",dt->name);
        pre_fprintf(indent,outfile,"if (%s%s.size > %s.size) return 1;\n",
                base, dt->name, sourceStr);
        pre_fprintf(indent,outfile,"if (%s%s.size < %s.size) return -1;\n",
                base, dt->name, sourceStr);

        pre_fprintf(indent,outfile,"if (%s%s.size > 0) {\n",base,dt->name);
        pre_fprintf(indent,outfile,"  // Compare raw *%s\n",dt->name);
        pre_fprintf(indent,outfile,"  const int s = memcmp((%s%s.value),%s.value,%s%s.size);\n",base,dt->name,sourceStr,base,dt->name);
        pre_fprintf(indent,outfile,"  if (s != 0) return s;\n");
        pre_fprintf(indent,outfile,"}\n");
    }
}





void compareNumeric(protocol* p,dataType* dt,FILE *outfile,char *base,int indent,char *sourceStr)
{
    if(dt->star && dt->size > 0)
    {
    }
    else if(dt->star)
    {
    }
    else if(dt->size > 0)
    {
        pre_fprintf(indent,outfile,"// Compare %s[%d]\n",dt->name,dt->size);
        pre_fprintf(indent,outfile,"for (int i=0; i < %d; ++i)\n",dt->size);
        pre_fprintf(indent,outfile," if (%s%s[i] > %s[i]) return 1;\n",base,dt->name,sourceStr);
        pre_fprintf(indent,outfile," if (%s%s[i] < %s[i]) return -1;\n",base,dt->name,sourceStr);
    }
    else
    {
        pre_fprintf(indent,outfile,"// Compare %s\n",dt->name);
        pre_fprintf(indent,outfile,"if (%s%s > %s) return 1;\n",base,dt->name,sourceStr);
        pre_fprintf(indent,outfile,"if (%s%s < %s) return -1;\n",base,dt->name,sourceStr);
    }
}



void compareStruct(protocol* p,dataType* dt,FILE *outfile,char *base,int indent,char *sourceStr)
{
    if(dt->star && dt->size > 0)
    {
    }
    else if(dt->star)
    {
    }
    else if(dt->size > 0)
    {
        pre_fprintf(indent,outfile,"/* Compare struct %s[%d] of type %s */\n",dt->name,dt->size,dt->typeName);
        pre_fprintf(indent,outfile,"for (int i=0; i < %d; ++i)\n",dt->size);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"  const int s = compare_%s_Message(&%s%s[i],&%s[i])) != 0)\n",dt->typeName,base,dt->name,sourceStr);
        pre_fprintf(indent,outfile,"  if (s != 0) return s;\n");
        pre_fprintf(indent,outfile,"}\n\n");
    }
    else
    {
        pre_fprintf(indent,outfile,"/* Compare structure %s of type %s*/\n",dt->name,dt->typeName);
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"  const int s = compare_%s_Message(&%s%s,&%s);\n",dt->typeName,base,dt->name,sourceStr);
        pre_fprintf(indent,outfile,"  if (s != 0) return s;\n");
        pre_fprintf(indent,outfile,"}\n");
    }
}
