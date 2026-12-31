#ifndef TEST_WINDOWS_H
#define TEST_WINDOWS_H
#include <stdint.h>
#include <time.h>
typedef uint32_t DWORD;
static inline int Beep(unsigned int hz,unsigned int ms) { (void)hz; (void)ms; return 1; }
static inline void Sleep(unsigned int ms) { (void)ms; }
static inline DWORD GetTickCount(void) { struct timespec t; timespec_get(&t,TIME_UTC); return (DWORD)((uint64_t)t.tv_sec*1000+t.tv_nsec/1000000); }
#endif
