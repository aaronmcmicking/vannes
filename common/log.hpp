#pragma once

#include <stdarg.h> 
#include <stdio.h> 
#include <stdlib.h> // exit
#include <string>
#include <sstream>

namespace VNES_LOG{

#define LOG(severity, format, ...) log(__FILE__, __LINE__, '\n', severity, format, ##__VA_ARGS__)

enum Severity{
    DEBUG = 1,
    INFO,
    WARN,
    ERROR,
    FATAL // fatals usually crash the program, but that is the responsibility of the caller 
};

void init_log(Severity level = Severity::WARN);
void set_log_level(Severity level);
Severity get_log_level();
void log(const char* __file__, int __line__, char endchar, Severity severity, const char* log_str, ...);

}
