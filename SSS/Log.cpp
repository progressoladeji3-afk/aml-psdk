#include "pch.h"
#include "../DaniloSource/ModPolicia/Log.h"
std::fstream Log::logfile;
std::fstream Log::updateFile;
bool Log::deepLogEnabled = false;
static LogFile sssLogFile;
LogFile Log::Level(LOG_LEVEL level) {
 sssLogFile.level=level; const char* date=FormatDate();
 if(level==LOG_BOTH||level==LOG_NORMAL) logfile<<date<<" ";
 if(level==LOG_BOTH||level==LOG_UPDATE||(level==LOG_DEEP_UPDATE&&deepLogEnabled)) updateFile<<date<<" ";
 return sssLogFile;
}
void Log::Open(std::string folder,std::string name) {
 logfile.open(folder+"/"+name+".log",std::ios::out|std::ios::app);
 updateFile.open(folder+"/"+name+"_update.log",std::ios::out|std::ios::app);
}
const char* Log::FormatDate() {
 static char date[64]; std::time_t now=std::time(nullptr); std::tm* tmv=std::localtime(&now);
 std::strftime(date,sizeof(date),"[%d/%m %H:%M:%S]",tmv); return date;
}
