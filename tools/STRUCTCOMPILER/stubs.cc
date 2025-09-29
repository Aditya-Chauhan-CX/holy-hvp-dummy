
#include "structCompiler.h"

int writeStubsRoutine(protocol* p,FILE *outfile)
{
    int retval=true;
    fprintf(outfile,"#include <%s.h>\n\n",p->name);// Linked List stuff

    for (auto dsp : p->stubs) {
        fprintf(outfile,"int print_%s_Message(const %s *p,const char *name,FILE *outfile,int indent)\n{\n\tpre_fprintf(indent,outfile,\"%s %%s \\n\",name);\n\treturn 1;\n}\n\n",dsp->name,dsp->name,dsp->name);
        fprintf(outfile,"int encode_%s_Message(const %s *p,unsigned char *data,int maxbuflen)\n{\n\treturn 0;//Return the number of bytes used to encode or error\n}\n\n",dsp->name,dsp->name);
        fprintf(outfile,"int decode_%s_Message(%s *p,unsigned char *data)\n{\n\treturn 0;//Return the number of bytes used to decode or error\n}\n\n",dsp->name,dsp->name);
        fprintf(outfile,"int free_%s_Message(%s *p)\n{\n\treturn 0;// none zero for error\n}\n\n",dsp->name,dsp->name);
        fprintf(outfile,"int copy_%s_Message(%s *dest,const %s *source)\n{\n\treturn 1; //Less than or equal 0 for error\n}\n\n",dsp->name,dsp->name,dsp->name);
        fprintf(outfile,"int compare_%s_Message(const %s *a,const %s *b)\n{\n\treturn 0;// same as strcmp\n}\n\n",dsp->name,dsp->name,dsp->name);
    }

    return retval;
}
