#include <stdio.h>
// #include "Base64.h"
#include <string.h>

#define BASE64_CODE
#include "base64_amlg.h"


int main(int argc, char* argv[]){
    int doTest = 0;
    for(int i = 0; i < argc; i++){
        if(strcmp(argv[i], "test") == 0) doTest = 1;
    }

    if(doTest) return test();

    return 0;
}