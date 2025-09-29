
#include "defstate.h"
#include <stdlib.h>
#include <string.h>
#include <strings.h>

extern "C" {
typedef int (*compar) (const void *, const void *);
}


static int defstate_strerror_compare(const defStateStruct *sp1,const defStateStruct *sp2)
{
    return sp1->num - sp2->num;
}

const char *defstate_strerror(const defStateStruct *sp,int size,int which)
{
    static char const * const unknown = "Unknown error";

    defStateStruct which_elem;
    which_elem.num = which;
    const defStateStruct* match_elem = (const defStateStruct*)bsearch(&which_elem,sp,size,sizeof(defStateStruct),(compar)defstate_strerror_compare);

    return match_elem ? match_elem->numStr : unknown;
}

int defstate_errornum(const defStateStruct *sp,int size,const char *error)
{
    int i;

    /* match case-sensitive first */
    for (i=0;i<size;i++)
        if (strcmp(sp[i].numStr,error) == 0)
            return sp[i].num;

    /* match case-insensitive if no match */
    for (i=0;i<size;i++)
        if (strcasecmp(sp[i].numStr,error) == 0)
            return sp[i].num;

    return -1;
}
