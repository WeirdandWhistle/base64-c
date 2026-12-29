#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
#include "Base64.h"
#include <limits.h>

unsigned char char_to_bits(char encoded, int variant){
    unsigned char c = (unsigned char)encoded;
    
    // uppercase letters
    if(64 < c && c < 91) return c - 65;
    // lowercase letters
    if(96 < c && c < 123) return (c - 97) + 26;
    // numbers
    if(47 < c && c < 58) return (c - 48) + 52;
    // extra
    if(variant == B64_ORIGINAL || variant == B64_ORIGINAL_NO_PADDING){
        if(c == '+') return 62;
        if(c == '/') return 63;
    } else if(variant == B64_URLSAFE || variant == B64_URLSAFE_NO_PADDING){
        if(c == '-') return 62;
        if(c == '_') return 63;
    }
    printf("unknown %02x\n", encoded);
    return 255;
}    
char bits_to_char(unsigned char bits, int variant){
    static const char arr[62] = {'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I', 'J', 'K', 'L', 'M', 'N', 'O', 'P', 'Q', 'R', 'S', 'T', 'U', 'V', 'W', 'X', 'Y', 'Z', 'a', 'b', 'c', 'd', 'e', 'f', 'g', 'h', 'i', 'j', 'k', 'l', 'm', 'n', 'o', 'p', 'q', 'r', 's', 't', 'u', 'v', 'w', 'x', 'y', 'z', '0', '1', '2', '3', '4', '5', '6', '7', '8', '9'};
    if(bits > 63) return 0;
    if(variant == B64_ORIGINAL || variant == B64_ORIGINAL_NO_PADDING){
        if(bits == 62) return '+';
        if(bits == 63) return '/';
    } else if(variant == B64_URLSAFE || variant == B64_ORIGINAL_NO_PADDING){
        if(bits == 62) return '-';
        if(bits == 63) return '_';
    } else {
        printf("unknown base64 variant! hex: %02x\n", bits);
    }
    
    return arr[bits];
}

static const unsigned char and_bits = 0b00111111;
// attempts to write trailing null. b64_len MAY be null. b64_len is strlen(b64) so DOES NOT include trailing null.
int bin2base64(char* const b64, const size_t b64_maxlen, const unsigned char* const bin, const size_t bin_len, size_t* b64_len, int variant){
    if(b64 == NULL || b64_maxlen == 0) return 1;
    if(bin == NULL || bin_len == 0) return 1;
   
    if(variant != B64_ORIGINAL && variant != B64_ORIGINAL_NO_PADDING && variant != B64_URLSAFE && variant != B64_URLSAFE_NO_PADDING) return 1;
    
    int do_padding = (variant == B64_ORIGINAL || variant == B64_URLSAFE) ? 1 : 0;

    size_t groups = (bin_len / 3);
    int extra_bytes = bin_len - groups * 3;
    
    // if(groups*4 > b64_maxlen) return 1;
    if(extra_bytes && do_padding && groups*4 + 4 > b64_maxlen) return 1;
    if(extra_bytes == 1 && !do_padding && groups*4 + 2 > b64_maxlen) return 1;
    if(extra_bytes == 2 && !do_padding && groups*4 +3 > b64_maxlen) return 1;
    if(!extra_bytes && groups*4 > b64_maxlen) return 1;
    
    // printf("%ld %d\n", groups, extra_bytes);

    size_t chars_written = 0;
    
    for(size_t i = 0; i < groups; i++){
        // printf("main loop %ld written %ld\n", i, chars_written);
        b64[i*4 + 0] = bits_to_char(((bin[i*3 + 0] >> 2))                       & and_bits, variant);
        b64[i*4 + 1] = bits_to_char(((bin[i*3 + 0] << 4) | (bin[i*3 + 1] >> 4)) & and_bits, variant);
        b64[i*4 + 2] = bits_to_char(((bin[i*3 + 1] << 2) | (bin[i*3 + 2] >> 6)) & and_bits, variant);
        b64[i*4 + 3] = bits_to_char(((bin[i*3 + 2]))                            & and_bits, variant);
        chars_written += 4;
    }
    // 0. no padding
    // 1. 1 byte => 2 padding blocks
    // 2. 2 bytes => 1 padding block
    if(extra_bytes == 0){
        // do nothing
    }
    else if(extra_bytes == 1){
        int i = groups;
        b64[i*4 + 0] = bits_to_char(((bin[i*3 + 0] >> 2)) & and_bits, variant);
        b64[i*4 + 1] = bits_to_char(((bin[i*3 + 0] << 4)) & and_bits, variant);
        chars_written += 2;
        if(do_padding){
            b64[i*4 + 2] = B64_PADDING_CHAR;
            b64[i*4 + 3] = B64_PADDING_CHAR;
            chars_written += 2;
        } 
    } else if(extra_bytes == 2){
        int i = groups;
        b64[i*4 + 0] = bits_to_char(((bin[i*3 + 0] >> 2))                       & and_bits, variant);
        b64[i*4 + 1] = bits_to_char(((bin[i*3 + 0] << 4) | (bin[i*3 + 1] >> 4)) & and_bits, variant);
        b64[i*4 + 2] = bits_to_char(((bin[i*3 + 1] << 2)) & and_bits, variant);
        chars_written += 3;
        if(do_padding){
            b64[i*4 + 3] = B64_PADDING_CHAR;
            chars_written += 1;
        }
    }
    if(b64_maxlen - chars_written > 0) b64[chars_written] = 0;
    if(b64_len != NULL) *b64_len = chars_written;

    return 0;
}

int test(){

    int test_num = 1;

    char b64[1000];
    size_t len;
    TEST_ENCODE("YWJj", b64, "abc", len, 4, B64_ORIGINAL);
    TEST_ENCODE("YWJjZA==", b64, "abcd", len, 8, B64_ORIGINAL);
    TEST_ENCODE("MTIzNDU2Nzg=", b64, "12345678", len, 12, B64_ORIGINAL);
    TEST_ENCODE("cXdlcnR5dWlvcFtdYXNkZmdoamtsOyd6eGN2Ym5tLC4=", b64, "qwertyuiop[]asdfghjkl;'zxcvbnm,.", len, 44, B64_ORIGINAL);
    TEST_ENCODE("Lw==", b64, "/", len, 4, B64_ORIGINAL);
    TEST_ENCODE("NTYyNw", b64, "5627", len, 6, B64_ORIGINAL_NO_PADDING);
    TEST_ENCODE("bG9ra2luZyBnb29kIQ", b64, "lokking good!", len, 18, B64_ORIGINAL_NO_PADDING);
    TEST_ENCODE("d29vb29vb29vb29vb29vb29vb29vb29vbyE", b64, "woooooooooooooooooooooooo!", len, 35, B64_ORIGINAL_NO_PADDING);
    TEST_ENCODE("Y3liZXJjaGVmMQ", b64, "cyberchef1", len, 14, B64_ORIGINAL_NO_PADDING);
    if(bin2base64(b64, 7, (unsigned char*)"abcd", 4, NULL, B64_ORIGINAL) == 0) {printf("nope\n"); return 1;} printf("Test #%d passed.\n", test_num); test_num++;

    return 0;
}