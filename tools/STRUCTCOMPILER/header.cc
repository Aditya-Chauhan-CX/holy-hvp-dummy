#include "structCompiler.h"
static void makeMaskItem(char *buffer,int bcount,int index);

int writeHeader(protocol* p,FILE *outfile)
{
    int retval=true;
    fprintf(outfile,"#ifndef %s_HEADER\n",p->dataStructs.back()->name);
    fprintf(outfile,"#define %s_HEADER\n",p->dataStructs.back()->name);
    fprintf(outfile,"#include <libmutils/libmutils.h>\n\n");// Linked List stuff
    fprintf(outfile,"#include <inttypes.h>\n\n");   // Standard sized ints

    if(!p->headers.empty())
    {
        fprintf(outfile,"/* User Includes */\n");
        for (auto& h : p->headers) {
            fprintf(outfile,"#include %s\n", h.c_str());
        }
        fprintf(outfile,"/* End User Includes */\n");
        fprintf(outfile,"\n\n");
    }

    fprintf(outfile,"#ifndef DEF_RAW_STRUCTCOMPILER\n");
    fprintf(outfile,"#define DEF_RAW_STRUCTCOMPILER\n\n");
    fprintf(outfile,"struct raw\n{\n\tunsigned long size;\n\tunsigned char *value;\n};\n\n");
    fprintf(outfile,"struct sraw\n{\n\tunsigned short size;\n\tunsigned char *value;\n};\n\n");
    fprintf(outfile,"#endif\n\n");

    for(auto& ins : p->headInserts) {
        fprintf(outfile,"%s\n", ins.c_str());
    }

    fprintf(outfile,"#define MALLOC_FAILED -100\n");
    fprintf(outfile,"#define BUFFER_OVERFLOW -200\n");
    fprintf(outfile,"#define INCOMPATIBLE_VERSIONS -300\n\n");
    fprintf(outfile,"#define PARSE_ERROR -300\n\n");
    fprintf(outfile,"#ifndef MIN\n");
    fprintf(outfile,"#define MIN(X,Y) ((X) < (Y) ? (X) : (Y))\n");
    fprintf(outfile,"#endif\n\n");
    fprintf(outfile,"#ifndef SC_ISPRESENT\n");
    fprintf(outfile,"#define SC_ISPRESENT(X,Y) ((X)->_presence_ & (Y))\n");
    fprintf(outfile,"#endif\n");
    fprintf(outfile,"#ifndef SC_SETPRESENT\n");
    fprintf(outfile,"#define SC_SETPRESENT(X,Y) ((X)->_presence_ |= (Y))\n");
    fprintf(outfile,"#endif\n");
    fprintf(outfile,"#ifndef SC_SETABSENT\n");
    fprintf(outfile,"#define SC_SETABSENT(X,Y) ((X)->_presence_ &= ~(Y))\n");
    fprintf(outfile,"#endif\n\n");

    for (auto ds : p->dataStructs)
        if (ds->externStruct==0)
            defineStructure(p, ds, outfile);

    fprintf(outfile,"#ifdef MAINLINE\n");
    fprintf(outfile,"#ifndef THEGLOBALSTUFF\n");
    fprintf(outfile,"const char *gDecode_Error_Message=NULL;\n");
    fprintf(outfile,"#define THEGLOBALSTUFF\n");
    fprintf(outfile,"#endif\n");
    fprintf(outfile,"#else\n");
    fprintf(outfile,"extern const char *gDecode_Error_Message;\n");
    fprintf(outfile,"#endif\n\n");

    fprintf(outfile,"#ifdef __cplusplus\n");
    fprintf(outfile,"extern \"C\" {\n");
    fprintf(outfile,"#endif\n");

    // if(extras->count)
    // {
    //  fprintf(outfile,"/* Extra functions */\n");
    //  for(ListNode* temp = extras->head; temp != NULL; temp=temp->next)
    //      fprintf(outfile,"%s\n",(char *)temp->data);
    //  fprintf(outfile,"/* End Extra functions */\n");
    //  fprintf(outfile,"\n\n");
    // }

    for (auto dsp : p->dataStructs) {
        if(dsp->externStruct==0)
        {
            if(gPrint) fprintf(outfile,"int print_%s_Message(const %s *p,const char *name,FILE *outfile,int indent);\n",dsp->name,dsp->name);
            if(gEncodeBinary) fprintf(outfile,"int encode_%s_Message(const %s *p,unsigned char *data,size_t maxbuflen);\n",dsp->name,dsp->name);
            if(gEncodeCSV) fprintf(outfile,"int encodeCSV_%s_Message(const %s *p,unsigned char *data,size_t maxbuflen);\n",dsp->name,dsp->name);
            if(gDecodeBinary) fprintf(outfile,"int decode_%s_Message(%s *p,unsigned char *data);\n",dsp->name,dsp->name);
            if(gDecodeCSV) fprintf(outfile,"int decodeCSV_%s_Message(%s *p,unsigned char *data);\n",dsp->name,dsp->name);
            if(gFree) fprintf(outfile,"int free_%s_Message(%s *p);\n",dsp->name,dsp->name);
            if(gCopy) fprintf(outfile,"int copy_%s_Message(%s *dest,const %s *source);\n",dsp->name,dsp->name,dsp->name);
            if(gCompare) fprintf(outfile,"int compare_%s_Message(const %s *a,const %s *b);\n",dsp->name,dsp->name,dsp->name);
            if(gNames) fprintf(outfile,"int %s_elementNames(LinkedList* list);\n",dsp->name);
        }
    }
    for (auto dsp : p->stubs) {
        if(gPrint) fprintf(outfile,"int print_%s_Message(const %s *p,const char *name,FILE *outfile,int indent);\n",dsp->name,dsp->name);
        if(gEncodeBinary) fprintf(outfile,"int encode_%s_Message(const %s *p,unsigned char *data,size_t maxbuflen);\n",dsp->name,dsp->name);
        if(gEncodeCSV) fprintf(outfile,"int encodeCSV_%s_Message(const %s *p,unsigned char *data,size_t maxbuflen);\n",dsp->name,dsp->name);
        if(gDecodeBinary) fprintf(outfile,"int decode_%s_Message(%s *p,unsigned char *data);\n",dsp->name,dsp->name);
        if(gDecodeCSV) fprintf(outfile,"int decodeCSV_%s_Message(%s *p,unsigned char *data);\n",dsp->name,dsp->name);
        if(gFree) fprintf(outfile,"int free_%s_Message(%s *p);\n",dsp->name,dsp->name);
        if(gCopy) fprintf(outfile,"int copy_%s_Message(%s *dest,const %s *source);\n",dsp->name,dsp->name,dsp->name);
        if(gCompare) fprintf(outfile,"int compare_%s_Message(const %s *a,const %s *b);\n",dsp->name,dsp->name,dsp->name);
        if(gNames) fprintf(outfile,"int %s_elementNames(LinkedList* list);\n",dsp->name);
    }
    if(gVersion > 0.0)
    {
            fprintf(outfile,"float getVersion_%s(void);\n",gName);
            fprintf(outfile,"void ignoreVersion_%s();\n",gName);
            fprintf(outfile,"void activateVersion_%s();\n",gName);
    }
    fprintf(outfile,"#ifdef __cplusplus\n");
    fprintf(outfile,"}\n");
    fprintf(outfile,"#endif\n");


    fprintf(outfile,"#endif\n\n");

    return retval;
}
void defineStructure(protocol* p,dataStruct* ds,FILE *outfile)
{
    int indent=0;
    short bcount;
    char ptype[20]="";
    fprintf(outfile,"/* %s structure */\n",ds->name);

    // Do Macros for choice's
    if(ds->isunion)
    {
        const int last = static_cast<int>(ds->dataTypes.size()) - 1;
        int index=0;
                fprintf(outfile, "enum %s_tag {\n", ds->name);
        for (auto dt : ds->dataTypes) {
            char buffer[1024];
            char *p=nullptr;
            sprintf(buffer,"%s_%s",ds->name,dt->name);
            p=&buffer[0];
            while(*p)
            {
                *p=toupper(*p);
                p++;
            }
                        const char* sep = (index < last) ? "," : "";
            fprintf(outfile,"  %s%s\n", buffer, sep);
            index++;
        }
        fprintf(outfile, "};\n\n");
    }

    // Do Macros for optionality
    if(ds->optionalCount > 0)
    {
        int index=0;
        if(ds->optionalCount <= 8)
        {
            bcount=sizeof(unsigned char);
            sprintf(ptype,"uint8_t");
        }
        else if(ds->optionalCount <= 16)
        {
            bcount=sizeof(unsigned short);
            sprintf(ptype,"uint16_t");
        }
        else if(ds->optionalCount <= 32)
        {
            bcount=sizeof(unsigned long);
            sprintf(ptype,"uint32_t");
        }
        else if(ds->optionalCount <= 64)
        {
            bcount=sizeof(unsigned long long);
            sprintf(ptype,"uint64_t");
        }
        else
        {
            fprintf(stderr,"Error optional field count in structure [%s] > 64 [%d]",ds->name,ds->optionalCount);
            exit(0);
        }

        for (auto dt : ds->dataTypes) {
            if(dt->optional > 0)
            {
                char buffer[1024];
                char buffer2[1024];
                char *p=nullptr;

                sprintf(buffer,"%s_%s_PRESENT",dt->name,ds->name);
                p=&buffer[0];

                while(*p)
                {
                    *p=toupper(*p);
                    p++;
                }
                makeMaskItem(buffer2,bcount,index++);
                fprintf(outfile,"#define %s\t%s\n",buffer,buffer2);
            }
        }
    }

    fprintf(outfile,"\nstruct %s\n{\n",ds->name);
    if(ds->optionalCount > 0)
        fprintf(outfile,"\t%s _presence_;\n",ptype);

    /* special case for unions */
    if(ds->isunion)
    {
        dataType* dt = ds->choice;
        indent=1;
        pre_fprintf(indent,outfile,"%s %s;\n",typeStrs[dt->type],dt->name);

        pre_fprintf(indent,outfile,"union\n");
        pre_fprintf(indent,outfile,"{\n");

    }

    for (auto dt : ds->dataTypes) {
        if(dt->premods & SC_LISTOF)
        {
            pre_fprintf(indent,outfile,"\t%s","LinkedList ");
        }
        else if(dt->premods & SC_ARRAYOF)
        {
            pre_fprintf(indent,outfile,"\t%s","DynamicArray ");
        }
        else
        {
            //special case for raw *
//          if(dt->type==SC_RAW && dt->star)
//              pre_fprintf(indent,outfile,"\tunsigned long %sSize;\n",dt->name);

            pre_fprintf(indent,outfile,"\t%s",premodStrs[dt->premods]);
            if(*premodStrs[dt->premods])
                fprintf(outfile," ");

            fprintf(outfile,"%s ",dt->type == SC_STRUCT? dt->typeName:typeStrs[dt->type]);
            if(dt->star)
                fprintf(outfile,"*");
        }
        fprintf(outfile,"%s",dt->name);
        if(dt->size > 0 && !(dt->premods & SC_LISTOF || dt->premods & SC_ARRAYOF))
            fprintf(outfile,"[%d]",dt->size);

        if(dt->premods & SC_LISTOF || dt->premods & SC_ARRAYOF)
        {
            fprintf(outfile,";\t/* type: ");
            fprintf(outfile,"%s ",dt->type == SC_STRUCT? dt->typeName:typeStrs[dt->type]);
            if(dt->star)
                fprintf(outfile,"*");
            fprintf(outfile,"*/\n");
        }
        else
            fprintf(outfile,";\n");
    }
    if(ds->isunion)
    {
        pre_fprintf(indent,outfile,"} u;\n");
    }
    fprintf(outfile,"};\n\n");
}

static void makeMaskItem(char *buffer,int bcount,int index)
{
        int what = 1 << (index % 4);
        int nibble = index / 4;
        int total_nibbles = bcount * 2;
    char *p=buffer;


    p+=sprintf(buffer,"0x");
    for(int i=(total_nibbles-1);i>=0;i--)
    {
        if(nibble==i)
            p+=sprintf(p,"%d",what);
        else
            p+=sprintf(p,"0");
    }
    scprint(2,"nibble %d/%d/%d [%s]\n",what,nibble,total_nibbles,buffer);
}
