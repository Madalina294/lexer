#include "lexer.h"
#include "utils.h"
#include <stdio.h>
#include <stdlib.h>

int main(){
    char *input=loadFile("test/testlex.c");
    Token *tokens=tokenize(input);
    FILE *out=fopen("test/personal_atoms_list.txt","w");
    if(!out){
        fprintf(stderr,"warning: nu s-a putut deschide tests/personal_atoms_list.txt pentru scriere, output-ul va fi scris la stdout\n");
        out = stdout;
    }
    showTokens(tokens, out);
    free(input);
    fclose(out);
    return 0;
}