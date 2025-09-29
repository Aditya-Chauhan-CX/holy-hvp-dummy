#include <libmutils/libmutils.h>
#include <errno.h>

int main (int argc, char **argv)
{
    char buffer[2048]="";
    FILE *infile=stdin;
    FILE *outfile=stdout;

    if(argc>=2)
    {
        if((infile=fopen(argv[1],"r"))==nullptr)
        {
            printf("Couldn't open file [%s]: %s\n",argv[1],strerror(errno));
            exit(0);
        }
    }
    if(argc==3)
    {
        char tmp[100];
        sprintf(tmp,"%s",argv[2]);
        if((outfile=fopen(tmp,"w"))==nullptr)
        {
            printf("Couldn't open file [%s]: %s\n",argv[1],strerror(errno));
            exit(0);
        }
    }

    while(!feof(infile) && fgets(buffer,1024,infile))
        if(buffer[0]=='#')
            break;

    while(!feof(infile))
    {
        char tmp[100]="";

        sscanf(buffer,"#%s",tmp);

        fprintf(outfile,"#ifdef DEFINE_PJS\n");
        fprintf(outfile,"char %s[]=\n",VALIDSTRBUF(tmp)?tmp:"");

        while(!feof(infile) && fgets(buffer,1024,infile))
        {
            char *p=buffer;
            if(buffer[0]=='#')
                break;

            buffer[strlen(buffer)-1]='\0';
//fprintf(stderr,"\n\np = %p, *p = %c\n",p,*p);
            while((p=strchr(p,'"')))
            {
//fprintf(stderr,"\n\np = %p, *p = %c\n",p,*p);
//fprintf(stderr,"p + 1 = %p, *p + 1 = %c\n",p+1,*(p+1));
                memmove(p+1,p,strlen(p)+1);
//fprintf(stderr,"\n\np = %p, *p = %c\n",p,*p);
                *p='\\';
                p+=2;
            }
            fprintf(outfile,"\t\"%s\\n\"\n",buffer);
        }
        fprintf(outfile,";\n");
        fprintf(outfile,"#else\n");
        fprintf(outfile,"extern char %s[];\n",VALIDSTRBUF(tmp)?tmp:"");
        fprintf(outfile,"#endif\n");
    }
}
