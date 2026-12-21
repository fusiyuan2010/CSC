#pragma once

#include <cstdint>
#include <ctime>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
void setDate(HANDLE out, int64_t date);
#else
#include <sys/stat.h>
#include <utime.h>
int64_t decimal_time(time_t tt);
time_t unix_time(int64_t date);
#endif
