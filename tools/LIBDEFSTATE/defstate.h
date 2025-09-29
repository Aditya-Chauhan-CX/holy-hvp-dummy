#ifndef DEFSTATE_H
#define DEFSTATE_H


struct defStateStruct {
    long num;
    const char *numStr;
};

const char *defstate_strerror(const defStateStruct *sp, int size, int which);
int defstate_errornum(const defStateStruct *sp, int size, const char *error);


#endif // DEFSTATE_H
