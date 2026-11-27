#pragma once
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <algorithm>
#define PROGMEM
#define IRAM_ATTR
#define MALLOC_CAP_DEFAULT 0
#define MALLOC_CAP_INTERNAL 0
#define MALLOC_CAP_SPIRAM 0
#define log_e(...) fprintf(stderr,__VA_ARGS__)
#define log_i(...) ((void)0)
#define log_d(...) ((void)0)
#define pgm_read_byte(p) (*(const uint8_t*)(p))
#define pgm_read_word(p) (*(const uint16_t*)(p))
#define pgm_read_dword(p) (*(const uint32_t*)(p))
inline void* heap_caps_malloc_prefer(size_t n,int,...){return malloc(n);}
