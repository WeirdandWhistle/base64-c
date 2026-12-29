# base64-c
Variouse Base64 Funcition including encoding/decoding in c. And also maybe HEX.

# How To use:
Just copy the source code into your project.  
 - `base64_amlg.h`
   
Or if you have a libary setup file use 

```bash
curl -Z -OLS https://raw.githubusercontent.com/WeirdandWhistle/base64-c/refs/heads/main/base64_amlg.c \
```

> The current checksum is `1ac9e0936b85e945f1c0ca08068d08d8e7c16dc1a550aae2fa30f9417a801632  base64_amlg.h` 

No need for credits or anything. Just use the code.  

### What's the API?
You have *2* main functions

> They all return `int`s that indicate failure. eg 0 = success, 1 = failure.

You can choose 1 of 4 variants:
 * `B64_ORIGINAL`
 * `B64_ORIGINAL_NO_PADDING`
 * `B64_URLSAFE_NO_PADDING`
 * `B64_URLSAFE`

1. `int bin2base64(char* const b64, const size_t b64_maxlen, const unsigned char* const bin, const size_t bin_len, size_t* b64_len, const int variant);`
    You proived an output `char` buffer (`b64`) of max size `b64_max_len`. Input your arbitray binary data (`bin`) of length `bin_size`. The final length of the base64 is stored into `b64_len`, if enough space is left after writing the base64 it will also insert a trailing `\0` byte (`*b64_len == strlen(b64)`).
2. `int base642bin(unsigned char* const bin, const size_t bin_maxlen, const char* const b64, const size_t b64_len, size_t* bin_len, const int ignore, const int variant);`
    You provide an ouput byte(`unsigned char`) buffer(`bin`) if max size `bin_maxlen`. Input base64 encoded string(`char[b64_len]`) into `b64` of length `b64_len`(with or without `\0` it's ignored either way). The actual length of the binary data is written into `bin_len`. If ignore is set to `1` then it will ignore bytes not in the base64 alphebet (eg `\n`,`\t`, or ` `), it doesn't always catch malformed base64 meaning you can think of it as `Strict mode` disabled in [CyberChef](https://cyberchef.org).

> The decoder is pretty good. It will handle most things you throw at it and throw away anything that doesn't belong.

# Demo the code:
```bash
git clone https://github.com/WeirdandWhistle/base64-c.git --depth 1
cd base64-c 
gcc main.c -o main
./main test
```

# Stuff thats super cool:
1. Let me ask you this question given a look up table of index (eg 1:A, 2:B, 3:C, etc...) how do you go backwards? You could:
    1. Scan the indexs until you find the write one. *BORING*! That is super slow and dumb it runs in big O(n) time. Which isn't much considering max n=64. but still...
    2. You could create a reverse look up table. Like a map or smth. But this is `c` NO MAP FOR YOU! *to much over head*.
    3. Binary Search. *stop*; get help.
    4. My Answer: Realise that chars are just numbers 🤯!<br> You can basicly just subtract 65 from the ASCII value and get the answer. This blew my mind. Now it is a little more complicated than that but still...
    The piece of code that I ended up using is:
    ```c
     // uppercase letters
    if(64 < c && c < 91) return c - 65;
    // lowercase kettes
    if(96 < c && c < 123) return (c - 97) + 26;
    // numbers
    if(47 < c && c < 58) return (c - 48) + 52;
    // extra
    if(c == '+') return 62; // '+'
    if(c == '/') return 63; // '/'
    ```
2. If you start to dig into how base64 works you can divise a way to never use the padding built into the spec.   
    I think its pretty cool that you can make the entire padding system redundent.
