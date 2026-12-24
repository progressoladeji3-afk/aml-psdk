#pragma once
#include "pch.h"
enum LOG_LEVEL { LOG_NORMAL, LOG_UPDATE, LOG_DEEP_UPDATE, LOG_BOTH };
class LogFile;
class Log {
public:
 static std::fstream logfile, updateFile;
 static bool deepLogEnabled;
 static LogFile Level(LOG_LEVEL level);
 static void Open(std::string folderPath, std::string fileName);
 static const char* FormatDate();
};
class LogFile {
public:
 LOG_LEVEL level = LOG_NORMAL;
 template<class T> LogFile& operator<<(const T& value) {
  if(level == LOG_BOTH || level == LOG_NORMAL) Log::logfile << value;
  if(level == LOG_BOTH || level == LOG_UPDATE || (level == LOG_DEEP_UPDATE && Log::deepLogEnabled)) Log::updateFile << value;
  return *this;
 }
 LogFile& operator<<(std::ostream& (*manip)(std::ostream&)) {
  if(level == LOG_BOTH || level == LOG_NORMAL) Log::logfile << manip;
  if(level == LOG_BOTH || level == LOG_UPDATE || (level == LOG_DEEP_UPDATE && Log::deepLogEnabled)) Log::updateFile << manip;
  return *this;
 }
};
