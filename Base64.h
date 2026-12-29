#ifndef BASE_64_HEADER
#define BASE_64_HEADER

    #define VARIENT_BASE64_NORMAL 0
    #define VARIENT_BASE64_EITHER -1
    #define VARIENT_BASE64_URL 1
    #define VARIENT_BASE64_FILESAFE 1

    #define B64_ORIGINAL 5
    #define B64_ORIGINAL_NO_PADDING 6
    #define B64_URLSAFE 7
    #define B64_URLSAFE_NO_PADDING 8
    
    #define B64_PADDING_CHAR '='

    // attempts to write trailing null. b64_len MAY be null. b64_len is strlen(b64) so DOES NOT include trailing null.
    int bin2base64(char* const b64, const size_t b64_maxlen, const unsigned char* const bin, const size_t bin_len, size_t* b64_len, const int variant);
    // does not expect trailing null. if set ignores out of alphebet chars
    int base642bin(unsigned char* const bin, const size_t bin_maxlen, const char* const b64, const size_t b64_len, size_t* bin_len, const int ignore, const int variant);

    #define ENCODED_LENGTH(BIN_LEN) ( (((size_t)(BIN_LEN) + 2u) / 3u) * 4u )

    #define TEST_ENCODE(should_be_b64, dest_buf, feed_bin, len_dest, should_be_len, variant) if(bin2base64(dest_buf, sizeof(dest_buf), (unsigned char*)(feed_bin), sizeof(feed_bin)-1, &len_dest, variant)) {printf("Test %d FAILED! rc was not 0. %s\n", test_num, feed_bin); return 1;} \
                                                                        else if(strcmp(dest_buf, should_be_b64)){printf("Test %d FAILED! %d | %s != %s\n", test_num, should_be_len, should_be_b64, dest_buf); return 1;}\
                                                                        else if(len_dest != should_be_len){printf("Test %d FAILED! The lenghts differed %d vs %ld\n", test_num, should_be_len, len_dest); return 1;} \
                                                                        printf("Test #%d passed.\n", test_num); test_num++;

    #define TEST_DECODE(should_be_bin, dest_buf, feed_b64, len_dest, should_be_len, should_ignore, variant) if(base642bin((unsigned char*)dest_buf, sizeof(dest_buf), feed_b64, sizeof(feed_b64)-1, &len_dest, should_ignore, variant)){printf("Test %d FAILED! rc was not 0. %s\n", test_num, feed_b64); return 1;} \
                                                                    else if(len_dest != should_be_len){printf("Test %d FAILED! Length mismatch %d != %ld\n", test_num, should_be_len, len_dest); return 1;} \
                                                                    else if(strcmp(should_be_bin, dest_buf)){printf("Test %d FAILED! '%s' != '%s'\n", test_num, should_be_bin, dest_buf); return 1;} \
                                                                    printf("Test #%d passed.\n", test_num); test_num++;

    // retuns 0 if fine otherwise 1
    int test();

#endif