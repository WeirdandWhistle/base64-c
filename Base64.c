#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
#include "Base64.h"
#include <limits.h>

unsigned char bitGroupFromChar(char encoded, int varient){
    unsigned char c = (unsigned char)encoded;
    
    // uppercase letters
    if(64 < c && c < 91) return c - 65;
    // lowercase letters
    if(96 < c && c < 123) return (c - 97) + 26;
    // numbers
    if(47 < c && c < 58) return (c - 48) + 52;
    // extra
    if(varient == VARIENT_BASE64_NORMAL || varient == VARIENT_BASE64_EITHER){
        if(c == '+') return 62;
        if(c == '/') return 63;
    } else if(varient == VARIENT_BASE64_URL){
        if(c == '-') return 62;
        if(c == '_') return 63;
    }

    if(c == '=') return 254;

    return 255;
}

char charFrom6BitGroup(unsigned char bits, int varient){
    static char arr[62] = {'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I', 'J', 'K', 'L', 'M', 'N', 'O', 'P', 'Q', 'R', 'S', 'T', 'U', 'V', 'W', 'X', 'Y', 'Z', 'a', 'b', 'c', 'd', 'e', 'f', 'g', 'h', 'i', 'j', 'k', 'l', 'm', 'n', 'o', 'p', 'q', 'r', 's', 't', 'u', 'v', 'w', 'x', 'y', 'z', '0', '1', '2', '3', '4', '5', '6', '7', '8', '9'};
    if(bits > 63) return 0;
    if(varient == VARIENT_BASE64_NORMAL || varient == VARIENT_BASE64_EITHER){
        if(bits == 62) return '+';
        if(bits == 63) return '/';
    } else if(varient == VARIENT_BASE64_URL){
        if(bits == 62) return '-';
        if(bits == 63) return '_';
    } else {
        printf("unknown base64 varient\n");
    }
    
    return arr[bits];
}

int get_base64_length_from_bin(unsigned long long* base64_length, unsigned long long bin_length, int padding){
    if(base64_length == NULL) return 1;
    *base64_length = 0;

    unsigned long long fullGroups = bin_length / 3;
    if(fullGroups > ULLONG_MAX / 4) return 1;
    unsigned long long temp = fullGroups * 4;
    unsigned long long remainder = bin_length % 3;
    if(remainder != 0){
        unsigned long long extra = padding ? 4 : (remainder == 1 ? 2 : 3);
        if(temp > ULLONG_MAX - extra) return 1;
        temp += extra;
    }
    *base64_length = temp;
    return 0;
}

int encodedStringLength(unsigned long long* outLength, char* chars, unsigned long long length){
    if(outLength == NULL) return 1;
    *outLength = 0;
    if(chars == NULL && length != 0) return 1;

    unsigned long long runningLength = 0;
    for(unsigned long long i = 0; i < length; i++){
        if(chars[i] == '=') continue;
        unsigned char value = bitGroupFromChar(chars[i], VARIENT_BASE64_EITHER);
        if(value < 64) runningLength++;
    }
    *outLength = runningLength;
    return 0;
}

int get_bin_length_from_base64(unsigned long long* bin_length, char* base64, unsigned long long base64_length){
    if(bin_length == NULL) return 1;
    *bin_length = 0;

    unsigned long long encodedLength = 0;
    if(encodedStringLength(&encodedLength, base64, base64_length)) return 1;
    if(encodedLength == 0){
        *bin_length = 0;
        return 0;
    }

    unsigned long long groups = encodedLength / 4;
    if(groups > ULLONG_MAX / 3) return 1;
    unsigned long long temp = groups * 3;
    unsigned long long remainder = encodedLength % 4;
    if(remainder == 0){
        *bin_length = temp;
        return 0;
    }
    if(remainder == 1) return 1;
    if(remainder == 2) {
        if(temp > ULLONG_MAX - 1) return 1;
        temp += 1;
    } else {
        if(temp > ULLONG_MAX - 2) return 1;
        temp += 2;
    }

    *bin_length = temp;
    return 0;
}

int decodeSmart(unsigned char* out, char* chars, unsigned long long length, int automaticPadding, int enforceAcceptedAlphabet, int logging, int varient){
    (void)automaticPadding;
    (void)logging;

    if(out == NULL || chars == NULL) return 1;
    if(varient != VARIENT_BASE64_NORMAL && varient != VARIENT_BASE64_URL && varient != VARIENT_BASE64_EITHER) return 1;

    unsigned long long outPos = 0;
    unsigned long long i = 0;

    while(i < length){
        unsigned char group[4] = {0};
        int count = 0;
        int sawPadding = 0;

        while(i < length && count < 4){
            char c = chars[i++];
            if(c == '='){
                sawPadding = 1;
                break;
            }

            unsigned char value = bitGroupFromChar(c, varient);
            if(value < 64){
                group[count++] = value;
            } else if(value == 255 && enforceAcceptedAlphabet){
                return 1;
            }
        }

        if(count == 0){
            if(sawPadding) break;
            continue;
        }
        if(count == 1) return 1;

        if(count >= 2){
            out[outPos++] = (unsigned char)(((group[0] << 2) & 0xFC) | ((group[1] >> 4) & 0x03));
        }
        if(count >= 3){
            out[outPos++] = (unsigned char)(((group[1] << 4) & 0xF0) | ((group[2] >> 2) & 0x0F));
        }
        if(count == 4){
            out[outPos++] = (unsigned char)(((group[2] << 6) & 0xC0) | (group[3] & 0x3F));
        }

        if(sawPadding) break;
    }

    return 0;
}

int base642bin(unsigned char* bin, char* base64, unsigned long long base64_length, int varient){
    return decodeSmart(bin, base64, base64_length, 1, 0, 0, varient);
}

int bin2base64(char* base64, unsigned char* bin, unsigned long long bin_length, int doPadding, int varient){
    if(base64 == NULL || (bin == NULL && bin_length != 0)) return 1;
    if(varient != VARIENT_BASE64_NORMAL && varient != VARIENT_BASE64_URL && varient != VARIENT_BASE64_EITHER) return 1;

    unsigned long long fullGroups = bin_length / 3;
    if(fullGroups > ULLONG_MAX / 4) return 1;
    unsigned long long temp = fullGroups * 4;
    unsigned long long extra;
    for(unsigned long long i = 0; i < fullGroups; i++){
        unsigned char b0 = bin[i*3 + 0];
        unsigned char b1 = bin[i*3 + 1];
        unsigned char b2 = bin[i*3 + 2];

        base64[i*4 + 0] = charFrom6BitGroup((b0 >> 2) & 0x3F, varient);
        base64[i*4 + 1] = charFrom6BitGroup(((b0 << 4) | (b1 >> 4)) & 0x3F, varient);
        base64[i*4 + 2] = charFrom6BitGroup(((b1 << 2) | (b2 >> 6)) & 0x3F, varient);
        base64[i*4 + 3] = charFrom6BitGroup(b2 & 0x3F, varient);
    }

    extra = bin_length - (fullGroups * 3);
    for(unsigned long long i = 0; i < fullGroups; i++){
        unsigned char b0 = bin[i*3 + 0];
        unsigned char b1 = bin[i*3 + 1];
        unsigned char b2 = bin[i*3 + 2];

        base64[i*4 + 0] = charFrom6BitGroup((b0 >> 2) & 0x3F, varient);
        base64[i*4 + 1] = charFrom6BitGroup(((b0 << 4) | (b1 >> 4)) & 0x3F, varient);
        base64[i*4 + 2] = charFrom6BitGroup(((b1 << 2) | (b2 >> 6)) & 0x3F, varient);
        base64[i*4 + 3] = charFrom6BitGroup(b2 & 0x3F, varient);
    }

    extra = bin_length - (fullGroups * 3);
    if(extra == 1){
        unsigned char b0 = bin[bin_length - 1];
        base64[fullGroups*4 + 0] = charFrom6BitGroup((b0 >> 2) & 0x3F, varient);
        base64[fullGroups*4 + 1] = charFrom6BitGroup((b0 << 4) & 0x3F, varient);
        if(doPadding){
            base64[fullGroups*4 + 2] = '=';
            base64[fullGroups*4 + 3] = '=';
        }
    } else if(extra == 2){
        unsigned char b0 = bin[bin_length - 2];
        unsigned char b1 = bin[bin_length - 1];
        base64[fullGroups*4 + 0] = charFrom6BitGroup((b0 >> 2) & 0x3F, varient);
        base64[fullGroups*4 + 1] = charFrom6BitGroup(((b0 << 4) | (b1 >> 4)) & 0x3F, varient);
        base64[fullGroups*4 + 2] = charFrom6BitGroup((b1 << 2) & 0x3F, varient);
        if(doPadding) base64[fullGroups*4 + 3] = '=';
    }

    return 0;
}

int test(){
    printf("======================\n");
    printf("Nothing should return here (if it does smth wrong):\n");
    int bad = 0;
    for(int i = 0; i < 64; i++){
        char firstC = charFrom6BitGroup(i, VARIENT_BASE64_NORMAL);
        if(firstC == 0) {
            printf("Problem on index %d = %c\n", i, firstC);
            bad = 1;
        }

        unsigned char bits = bitGroupFromChar(firstC, VARIENT_BASE64_NORMAL);
        if(bits != i) {
            bad = 1;
            printf("Problem on index %d; %c => %d\n", i, firstC, bits);
        }
    }

    if(1){
        printf("======================\n");
        char encoded[5] = {0};
        unsigned char toEncode[] = "123";

        bin2base64(encoded, toEncode, 3, 1, VARIENT_BASE64_NORMAL);
        if(strcmp("MTIz", encoded)) bad = 1;
        // printf("#1: %d\n", strcmp("MTIz", encoded));
        printf("'123' encoded as '%s' should be 'MTIz'.\n", encoded);
        
        unsigned char toEncode2[] = "abc";
        bin2base64(encoded, toEncode2, 3, 1, VARIENT_BASE64_NORMAL);
        if(strcmp("YWJj", encoded)) bad = 2;
        printf("'abc' encoded as '%s' should be 'YWJj'.\n", encoded);

        unsigned char toEncode3[] = "xy";
        bin2base64(encoded, toEncode3, 2, 1, VARIENT_BASE64_NORMAL);
        if(strcmp("eHk=", encoded)) bad = 3;
        printf("'xy'  encoded as '%s' should be 'eHk='.\n", encoded);

        memset(encoded, 0, sizeof(encoded));
        unsigned char toEncode4[] = "!";
        bin2base64(encoded, toEncode4, 1, 0, VARIENT_BASE64_NORMAL);
        if(strcmp("IQ", encoded)) bad = 4;
        printf("'!'   encoded as '%s' should be 'IQ'. (padding is turned off)\n", encoded);

        char encoded2[100] = {0};
        unsigned char toEncode5[] = "Hello, World! It is a lovely day to day; would you say so..?";
        bin2base64(encoded2, toEncode5, sizeof(toEncode5)-1, 1, VARIENT_BASE64_NORMAL);
        if(strcmp("SGVsbG8sIFdvcmxkISBJdCBpcyBhIGxvdmVseSBkYXkgdG8gZGF5OyB3b3VsZCB5b3Ugc2F5IHNvLi4/", encoded2)) bad = 11;
        printf("      encoded as '%s' should be 'SGVsbG8sIFdvcmxkISBJdCBpcyBhIGxvdmVseSBkYXkgdG8gZGF5OyB3b3VsZCB5b3Ugc2F5IHNvLi4/'\n", encoded2);
    }
    if(1){
        printf("======================\n");

        char encoded1[] = "YWJj";
        unsigned char decoded1[4] = {0};
        base642bin(decoded1, encoded1, 4, VARIENT_BASE64_NORMAL);
        if(memcmp("abc", decoded1, 3)) bad = 5;
        printf("decoded 'YWJj' to '%s', should be 'abc'.\n", decoded1);

        char encoded2[] = "YWJjYW==";
        unsigned char decoded2[5] = {0};
        base642bin(decoded2, encoded2, sizeof(encoded2)-1, VARIENT_BASE64_NORMAL);
        if(memcmp("abca", decoded2, 4)) bad = 6;
        printf("decoded 'YWJjYW==' to '%s', should be 'abca'.\n", decoded2);

        char encoded3[] = "YWJjYWJ=";
        unsigned char decoded3[6] = {0};
        base642bin(decoded3, encoded3, sizeof(encoded3)-1, VARIENT_BASE64_NORMAL);
        if(memcmp("abcab", decoded3, 5)) bad = 7;
        printf("decoded 'YWJjYWJ=' to '%s', should be 'abcab'.\n", decoded3);

        char encoded4[] = "Y - - - - - - W - -- - -- - - ,. , ., .J   j,.,.,-,.,.,-()Y  W J=";
        unsigned char decoded4[6] = {0};
        base642bin(decoded4, encoded4, sizeof(encoded4)-1, VARIENT_BASE64_NORMAL);
        if(memcmp("abcab", decoded4, 5)) bad = 8;
        printf("decoded '%s' to '%s', should be 'abcab'.\n", encoded4, decoded4);

        char encoded5[] = "IQ";
        unsigned char decoded5[6] = {0};
        base642bin(decoded5, encoded5, sizeof(encoded5)-1, VARIENT_BASE64_NORMAL);
        if(memcmp("!", decoded5, 1)) bad = 9;
        printf("decoded '%s' to '%s', should be '!'.\n", encoded5, decoded5);

        char encoded6[] = "I";
        unsigned char decoded6[6] = {0};
        base642bin(decoded6, encoded6, sizeof(encoded6)-1, VARIENT_BASE64_NORMAL);
        if(memcmp("", decoded6, 1)) bad = 10;
        printf("decoded '%s' to '%s', should be ''.\n", encoded6, decoded6);
    }
    if(1){ // automated random testing
        printf("======================\n");

        srand(time(NULL));
        unsigned long long length = (rand() % 100) + 50;
        unsigned char* arr = malloc(length);
        unsigned char* arrCheck = NULL;
        char* charArr = NULL;
        
        unsigned long long charArrLength = -1;
        get_base64_length_from_bin(&charArrLength, length, 1);
        charArr = malloc(charArrLength+1);
        if(charArr != NULL) charArr[charArrLength] = 0;
        if(arr == NULL) goto exit_if;
        if(charArr == NULL) goto exit_if;
        

        // randomize data
        for(unsigned long long i = 0; i < length; i++){
            arr[i] = rand();
        }

        // generate char arr (aka encode data)
        bin2base64(charArr, arr, length, 1, VARIENT_BASE64_NORMAL);

        // printf("decoding data in question: %s\n", charArr);

        // decode data
        unsigned long long arrCheckLength = -1;
        get_bin_length_from_base64(&arrCheckLength, charArr, charArrLength);
        // printf("length rc: %d\n", rc);
        if(arrCheckLength != length) {
            printf("OOOHHHHHH.... thats such a simple fix! len: %lld; arrCheckLength: %lld \n", length, arrCheckLength);
        }
        arrCheck = malloc(arrCheckLength);
        if(arrCheck == NULL) goto exit_if;

        base642bin(arrCheck, charArr, charArrLength, VARIENT_BASE64_NORMAL);

        // make sure its the same
        int good = 1;
        for(unsigned long long i = 0; i < arrCheckLength; i++){
            if(arr[i] != arrCheck[i]) {
                printf("broke at index %lld!\n", i);
                good = 0;
                break;
            }
        }

        // printf("Dumping start: "); print_hex(arr, length);
        // printf("Dumping end  : "); print_hex(arrCheck, arrCheckLength);

        if(!good) {
            printf("Not good! Automated random encoder/decoder test failed.\n");
            bad = 37;
        }
        else printf("Good! Automated random encoder/decoder test worked.\n");


        exit_if:
        free(arr);
        free(charArr);
        free(arrCheck);

    }
    if(!bad){
        printf("======================\n");
        printf("Summary: All tests passed.\n");
    }
    else printf("Exit Code: %d\n", bad);
    
    printf("======================\n");
    

    return bad;
}