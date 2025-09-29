%{
#include "yaccstuff.hh"
	bool isDataType(const char* name);
%}

%option nounput noinput
%array

KEY             if|then|do|while
DT              sraw|raw|char|short|long|float|double
WHITESPACE      [ \t\n]
DIGIT           [0-9]
ID              [a-zA-Z_][a-zA-Z0-9_]*
HEADER          [a-zA-Z_][a-zA-Z0-9_]*\.h
HEADERANGLE     <[^>]+>
HEADERDQUOT     \"[^\"]+\"

COMMENT         (\/\/|\#).*
HEADERIN        header[ \t].*
%%

"*"                             return STAR;
extern                          return EXTERN;
stubs                           return STUBS;

include                         return INCLUDE;
version                         return VERSION;
checkv                          return CHECKVERSION;
{DIGIT}+(\.{DIGIT}+)?           return FLOAT;

\$Rev\:[ \t]{DIGIT}+(\.{DIGIT}+)?[ \t]\$        return VERSIONSTR;
\$LastChangedRevision\:[ \t]{DIGIT}+[ \t]\$     return LVERSIONSTR;
\$Revision\:[ \t]{DIGIT}+(\.{DIGIT}+)?[ \t]\$   return RVERSIONSTR;

struct                          return STRUCT;
union                           return UNION;
listof                          return LISTOF;
unsigned                        return UNSIGNED;
arrayof                         return ARRAYOF;
optional                        return OPTIONAL;
"["[ \t]*{DIGIT}+[ \t]*"]"      return ARRAY;
{DT}+                           return DATATYPE;
{KEY}                           return KEYWORD;
{ID}                            {
					if (isDataType(yytext))
						return DATATYPE;
					return IDENTIFIER;
                                }

{HEADERIN}                      return HEADERIN;
{HEADERANGLE}                   return HEADERNAME;
{HEADERDQUOT}                   return HEADERNAME;

"+"|"-"|"*"|"/"                 return OPERATOR;
"{"                             return START_BLOCK;
"}"                             return END_BLOCK;
";"                             return END_STATEMENT;

{WHITESPACE}+                   ;
{COMMENT}                       ;

.                               return UNRECOGNISED_CHAR;

%%
int yywrap(void)
{
  return 1;
}
