
#include "structCompiler.h"

void printType(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void printStruct(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void printLong(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void printShort(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void printRaw(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void printSraw(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void printChar(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void printListOf(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void printArrayOf(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void printFloat(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);
void printDouble(protocol* p,dataType* dt,FILE *outfile,char *base,int indent);

int writePrintRoutine(protocol* p,FILE *outfile)
{
    int retval=true;
    char base[128];

    for (auto dsp : p->dataStructs) {
        if(dsp->externStruct==0)
        {
            sprintf(base,"p->");
            fprintf(outfile,"int print_%s_Message(const %s *p,const char *name,FILE *outfile,int indent)\n{\n",dsp->name,dsp->name);
            fprintf(outfile,"  if (p == 0) return -1;\n");

            fprintf(outfile,"  pthread_mutex_lock(&glob_logMutex);\n"); // this mutex is recursive

            if(dsp->versionCheck && gVersion > 0.0)
            {
                fprintf(outfile,"  if(gSCVersionTmp_%s > 0.0 && gSCVersion_%s > 0.0) {\n",gName,gName);
                fprintf(outfile,"    pre_fprintf(indent,outfile,\"%s: v%f\\n\");\n",gName,gVersion);
                fprintf(outfile,"  }\n");

            }
            printStructure(p,dsp,outfile,base,1);

            fprintf(outfile,"  pthread_mutex_unlock(&glob_logMutex);\n");
            fprintf(outfile,"  return 0;\n}\n");
        }
    }
    return retval;
}

void printStructure(protocol* p,dataStruct* ds,FILE *outfile,char *base,int indent)
{
    pre_fprintf(indent, outfile, "// Print %s\n", ds->name);
    pre_fprintf(indent, outfile, "if (name && name[0] != '(') {\n");
    pre_fprintf(indent, outfile,  "  pre_fprintf(indent, outfile, \"%%s: {\\n\", name);\n", indent, outfile);
    pre_fprintf(indent, outfile,  "} else {\n");
    pre_fprintf(indent, outfile,  "  pre_fprintf(indent, outfile, \"{\\n\");\n", indent, outfile);
    pre_fprintf(indent, outfile,  "}\n");
    pre_fprintf(indent, outfile,  "++indent;\n");

    // Union processing
    if(ds->isunion)
    {
        int index=0;
        dataType* dt = ds->choice;

        pre_fprintf(indent,outfile,"  pre_fprintf(indent,outfile,\"{\\n\");\n");

        pre_fprintf(indent,outfile,"  switch(%s%s) {\n",base,dt->name);
        indent++;
        strcat(base,"u.");
        for (auto dt : ds->dataTypes) {
            pre_fprintf(indent,outfile,"case %d: {\n",index);
            indent++;
            scprint(2, "premod=%d star=%d type=%s postmod = %d size = %d name = %s\n",dt->premods,dt->star,dt->type==SC_STRUCT?dt->typeName:typeStrs[dt->type],dt->postmods,dt->size,dt->name);

            if(dt->optional) pre_fprintf(indent,outfile,"\t");
            optionalCheckStart("p",dt,ds,&indent,outfile);

            if(dt->premods & SC_LISTOF)
                printListOf(p,dt,outfile,base,indent);
            else if(dt->premods & SC_ARRAYOF)
                printArrayOf(p,dt,outfile,base,indent);
            else
                printType(p,dt,outfile,base,indent);

            if(dt->optional) pre_fprintf(indent,outfile,"\t");
            optionalCheckEnd(dt,ds,&indent,outfile);

            indent--;
            pre_fprintf(indent,outfile,"}\n");
            pre_fprintf(indent,outfile,"break;\n");
            index++;
        }
        indent--;
        pre_fprintf(indent,outfile,"}\n");
        pre_fprintf(indent,outfile,"pre_fprintf(indent,outfile,\"} u;\\n\");\n");
        indent--;
        pre_fprintf(indent,outfile,"indent--;\n");
    }
    else
    {
        pre_fprintf(indent,outfile,"// Print %s structure\n",ds->name);
        for (auto dt : ds->dataTypes) {
            scprint(2, "premod=%d star=%d type=%s postmod = %d size = %d name = %s\n",dt->premods,dt->star,dt->type==SC_STRUCT?dt->typeName:typeStrs[dt->type],dt->postmods,dt->size,dt->name);

            if(dt->optional) pre_fprintf(indent,outfile,"\t");
            optionalCheckStart("p",dt,ds,&indent,outfile);

            if(dt->premods & SC_LISTOF)
                printListOf(p,dt,outfile,base,indent);
            else if(dt->premods & SC_ARRAYOF)
                printArrayOf(p,dt,outfile,base,indent);
            else
                printType(p,dt,outfile,base,indent);

            if(dt->optional) fprintf(outfile,"\t");
            optionalCheckEnd(dt,ds,&indent,outfile);
        }

    }
    pre_fprintf(indent, outfile,  "if (indent != 0) --indent;\n");
    pre_fprintf(indent, outfile,  "  pre_fprintf(indent, outfile, \"}\\n\");\n", indent, outfile);
}

void printType(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
{
    switch(dt->type)
    {
        case SC_CHAR:
            printChar(p,dt,outfile,base,indent);
        break;
        case SC_RAW:
            printRaw(p,dt,outfile,base,indent);
        break;
        case SC_SRAW:
            printSraw(p,dt,outfile,base,indent);
        break;
        case SC_SHORT:
            printShort(p,dt,outfile,base,indent);
        break;
        case SC_LONG:
            printLong(p,dt,outfile,base,indent);
        break;
        case SC_FLOAT:
            printFloat(p,dt,outfile,base,indent);
        break;
        case SC_DOUBLE:
            printDouble(p,dt,outfile,base,indent);
        break;
        case SC_STRUCT:
            printStruct(p,dt,outfile,base,indent);
        break;
    }
}
void printListOf(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
{
    dataType tdt;
    static unsigned int count=0;
    memcpy(&tdt,dt,sizeof(dataType));

    // Set count of list
    pre_fprintf(indent,outfile,"if (%s%s.count == 0) {\n",base,dt->name);
    ++indent;
    pre_fprintf(indent,outfile,  "pre_fprintf(indent,outfile,\"%s: []\\n\");\n",*dt->name!='('?dt->name:"");
    --indent;
    pre_fprintf(indent,outfile,"} else {\n");
    ++indent;
    pre_fprintf(indent,outfile,"pre_fprintf(indent,outfile,\"%s: [\\n\");\n",*dt->name!='('?dt->name:"");

    pre_fprintf(indent,outfile,"++indent;\n");

    pre_fprintf(indent,outfile,"for (ListNode* list=%s%s.head; list != 0; list=list->next) {\n",base,dt->name);

    ++indent;
    pre_fprintf(indent,outfile,"%s *tmp%d=(%s *)list->data;\n",dt->type==SC_STRUCT ? dt->typeName:typeStrs[dt->type],count,dt->type==SC_STRUCT ? dt->typeName:typeStrs[dt->type]);
    //pre_fprintf(indent,outfile,"  pre_fprintf(indent++,outfile,\"\\t{\\n\");\n");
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

    printType(p,&tdt,outfile,nbase,indent);
    --indent;
    pre_fprintf(indent,outfile,"}\n");

    pre_fprintf(indent,outfile,"--indent;\n");
    pre_fprintf(indent,outfile,"pre_fprintf(indent,outfile,\"]\\n\");\n");
    --indent;
    pre_fprintf(indent,outfile,"}\n");
}


void printArrayOf(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
{
    dataType tdt;
    static unsigned int count=0;
    memcpy(&tdt,dt,sizeof(dataType));

    // Set count of list
    pre_fprintf(++indent,outfile,"{\n");
    pre_fprintf(++indent,outfile,"long arrayindex=0;\n");
    pre_fprintf(indent,outfile,"long arraysize=0;\n");
    pre_fprintf(indent,outfile,"/* Extract size of array */\n");
    pre_fprintf(indent,outfile,"arraysize=SizeDynamicArray(&(%s%s));\n",base,dt->name);
    pre_fprintf(indent,outfile,"indent++;\n");
    pre_fprintf(indent,outfile,"pre_fprintf(indent,outfile,\"arrayof %s %s\\n\");\n",dt->type==SC_STRUCT ? dt->typeName:typeStrs[dt->type],dt->name);
    pre_fprintf(indent,outfile,"pre_fprintf(indent,outfile,\"{\\n\");\n");
    pre_fprintf(indent,outfile,"for(arrayindex=0;arrayindex<arraysize;arrayindex++)\n",base,dt->name);
    pre_fprintf(indent++,outfile,"{\n");
    pre_fprintf(indent,outfile,"%s *tmp%d=(%s *)ElemDynamicArray(&(%s%s),arrayindex);\n",dt->type==SC_STRUCT ? dt->typeName:typeStrs[dt->type],count,dt->type==SC_STRUCT ? dt->typeName:typeStrs[dt->type],base,dt->name);

    pre_fprintf(indent,outfile,"pre_fprintf(indent++,outfile,\"\\t{\\n\");\n");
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
    sprintf(tdt.name,"((%s *)tmp%d))",dt->type==SC_STRUCT ? dt->typeName:typeStrs[dt->type],count++);
    printType(p,&tdt,outfile,nbase,indent);
    pre_fprintf(indent,outfile,"pre_fprintf(--indent,outfile,\"\\t},\\n\");\n");

    pre_fprintf(--indent,outfile,"}\n");
    pre_fprintf(indent,outfile,"indent--;\n");
    pre_fprintf(indent,outfile,"pre_fprintf(indent,outfile,\"\t}\\n\");\n");
    pre_fprintf(--indent,outfile,"}\n");
}


void printChar(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
{
    if(dt->star && dt->size > 0)
    {
    }
    else if(dt->star)
    {
        pre_fprintf(indent,outfile,"if (VALIDSTR(%s%s)) {\n",base,dt->name);
        pre_fprintf(indent,outfile,"  pre_fprintf(indent,outfile,\"%s: \\\"%%s\\\"\\n\", %s%s);\n",*dt->name!='('?dt->name:"", base, dt->name);
        pre_fprintf(indent,outfile,"}\n");
        pre_fprintf(indent,outfile,"else {\n");
        pre_fprintf(indent,outfile,"  pre_fprintf(indent,outfile,\"%s: null\\n\");\n",*dt->name!='('?dt->name:"");
        pre_fprintf(indent,outfile,"}\n");
    }
    else if(dt->size > 0)
    {
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"  pre_fprintf(indent,outfile,\"%s: \\\"%%s\\\"\\n\", %s%s);\n",*dt->name!='('?dt->name:"", base,dt->name);
        pre_fprintf(indent,outfile,"}\n");
    }
    else
    {
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"  char tstr[30];\n");
        pre_fprintf(indent,outfile,"  if(isprint(%s%s) && !isspace(%s%s))\n",base,dt->name,base,dt->name);
        pre_fprintf(indent,outfile,"    sprintf(tstr,\"'%%c'\",%s%s);\n",base,dt->name);
        pre_fprintf(indent,outfile,"  else\n");
        pre_fprintf(indent,outfile,"    sprintf(tstr,\"0x%%02X\",%s%s);\n",base,dt->name);
        pre_fprintf(indent,outfile,"  pre_fprintf(indent,outfile,\"%s: %%s\\n\",tstr);\n",*dt->name!='('?dt->name:"");
        pre_fprintf(indent,outfile,"}\n");
    }
}
void printSraw(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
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
        pre_fprintf(indent,outfile,"{\n");
        pre_fprintf(indent,outfile,"  size_t tindex=0;\n");
        pre_fprintf(indent,outfile,"  short tshort=MIN(10,%s%s.size);\n",base,dt->name);
        pre_fprintf(indent,outfile,"  pre_fprintf(indent,outfile,\"%s%s %s[%%u] = \\\"\",%s%s.size);\n",(dt->premods & SC_UNSIGNED)?"unsigned ":"",typeStrs[dt->type],*dt->name!='('?dt->name:"",base,dt->name);
        pre_fprintf(indent,outfile,"  while(tshort-- > 0)\n");
        pre_fprintf(indent,outfile,"    fprintf(outfile,\"%%02X, \",(unsigned char)%s%s.value[tindex++]);\n",base,dt->name);
        pre_fprintf(indent,outfile,"  fprintf(outfile,\"\\\"\\n\");\n");
        pre_fprintf(indent,outfile,"}\n");
    }
}
void printRaw(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
{
    if(dt->star && dt->size > 0)
    {
    }
    else if(dt->star)
    {
//      pre_fprintf(indent,outfile,"  tindex=0;\n");
//      pre_fprintf(indent,outfile,"  tulong=MIN(10,%s%sSize);\n",base,dt->name);
//      pre_fprintf(indent,outfile,"  pre_fprintf(indent,outfile,\"\  %s%s %s[%%u] = \\\"\",%s%sSize);\n",(dt->premods & SC_UNSIGNED)?"unsigned ":"",typeStrs[dt->type],dt->name,base,dt->name);
//      pre_fprintf(indent,outfile,"  while(tulong-- > 0)\n");
//      pre_fprintf(indent,outfile,"    fprintf(outfile,\"%%02X, \",(unsigned char)%s%s[tindex++]);\n",base,dt->name);
//      pre_fprintf(indent,outfile,"  fprintf(outfile,\"\\\"\\n\");\n");
    }
    else if(dt->size > 0)
    {
//      pre_fprintf(indent,outfile,"  tindex=0;\n");
//      pre_fprintf(indent,outfile,"  tshort=MIN(10,%d);\n",dt->size);
//      pre_fprintf(indent,outfile,"  pre_fprintf(indent,outfile,\"\  %s%s %s[%d] = \\\"\");\n",(dt->premods & SC_UNSIGNED)?"unsigned ":"",typeStrs[dt->type],dt->name,dt->size);
//      pre_fprintf(indent,outfile,"  while(tshort--)\n");
//      pre_fprintf(indent,outfile,"    fprintf(outfile,\"%%02X, \",(unsigned char)%s%s[tindex++]);\n",base,dt->name);
//      pre_fprintf(indent,outfile,"  fprintf(outfile,\"\\\"\\n\");\n");
    }
    else
    {
        pre_fprintf(indent,outfile,"  {\n");
        pre_fprintf(indent,outfile,"    size_t tindex=0;\n");
        pre_fprintf(indent,outfile,"    size_t tulong=MIN(10UL,%s%s.size);\n",base,dt->name);
        pre_fprintf(indent,outfile,"    pre_fprintf(indent,outfile,\"%s%s %s[%%u] = \\\"\",%s%s.size);\n",(dt->premods & SC_UNSIGNED)?"unsigned ":"",typeStrs[dt->type],*dt->name!='('?dt->name:"",base,dt->name);
        pre_fprintf(indent,outfile,"    while(tulong-- > 0)\n");
        pre_fprintf(indent,outfile,"      fprintf(outfile,\"%%02X, \",(unsigned char)%s%s.value[tindex++]);\n",base,dt->name);
        pre_fprintf(indent,outfile,"    fprintf(outfile,\"\\\"\\n\");\n");
        pre_fprintf(indent,outfile,"}\n");
    }
}

void printNumber(protocol* p,dataType* dt,FILE *outfile,char *base,int indent, const char* format)
{
    if(dt->star && dt->size > 0) {}
    else if(dt->star) {}
    else if(dt->size > 0) {
        if (dt->name[0] != '(')
            pre_fprintf(indent,outfile,"pre_fprintf(indent,outfile,\"%s: [\");\n", dt->name);
        else
            pre_fprintf(indent,outfile,"pre_fprintf(indent,outfile,\"[\");\n");

        pre_fprintf(indent,outfile,"for ( int i=0; i < %d; ++i) {\n",dt->size);
        pre_fprintf(indent,outfile,"  fprintf(outfile,\" %s\", %s%s[i]);\n", format, base,dt->name);
        pre_fprintf(indent,outfile,"}\n");
        pre_fprintf(indent,outfile,"pre_fprintf(indent,outfile,\"]\\n\");\n");
    }
    else
    {
        if (dt->name[0] != '(')
            pre_fprintf(indent,outfile,"  pre_fprintf(indent,outfile,\"\%s: %s\\n\",%s%s);\n",dt->name, format, base,dt->name);
        else
            pre_fprintf(indent,outfile,"  pre_fprintf(indent,outfile,\"%s\\n\",%s%s);\n", format, base,dt->name);
    }
}

void printShort(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
{
    const char* format = (dt->premods & SC_UNSIGNED) ? "%hu" : "%hd";
    printNumber(p, dt, outfile, base, indent, format);
}


void printLong(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
{
    const char* format = (dt->premods & SC_UNSIGNED) ? "%lu" : "%ld";
    printNumber(p, dt, outfile, base, indent, format);
}

void printFloat(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
{
    const char* format = "%f";
    printNumber(p, dt, outfile, base, indent, format);
}

void printDouble(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
{
    const char* format = "%lf";
    printNumber(p, dt, outfile, base, indent, format);
}


void printStruct(protocol* p,dataType* dt,FILE *outfile,char *base,int indent)
{
    if(dt->star && dt->size > 0)
    {
    }
    else if(dt->star)
    {
        pre_fprintf(indent,outfile,"/* Print structure %s of type %s*/\n",dt->name,dt->typeName);
        pre_fprintf(indent,outfile,"print_%s_Message(%s%s,\"%s\",outfile,indent);\n",dt->typeName,base,dt->name,dt->name);
    }
    else if(dt->size > 0)
    {
        pre_fprintf(indent,outfile,"/* Print structure[%d] of type %s */\n",dt->size,dt->typeName);
        pre_fprintf(indent,outfile,"pre_fprintf(indent,outfile,\"[\\n\");\n");
        pre_fprintf(indent,outfile,"for (int i=0; i < %d; ++i) {\n",dt->size);
        pre_fprintf(indent,outfile,"  print_%s_Message(&%s%s[i],\"%s\",outfile,indent+1);\n",dt->typeName,base,dt->name,dt->name);
        pre_fprintf(indent,outfile,"}\n");
        pre_fprintf(indent,outfile,"pre_fprintf(indent,outfile,\"]\\n\");\n");
    }
    else
    {
        pre_fprintf(indent,outfile,"/* Print structure %s of type %s*/\n",dt->name,dt->typeName);
        pre_fprintf(indent,outfile,"print_%s_Message(&%s%s,\"%s\",outfile,indent);\n",dt->typeName,base,dt->name,dt->name);
    }
}
