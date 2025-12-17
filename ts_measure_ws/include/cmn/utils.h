#ifndef __UTILS_H__
#define __UTILS_H__
// #include <sched.h>
// #include <stdio.h>
#include <sys/stat.h>
#include <sys/types.h>
// #include <unistd.h>
// #include <iostream>
#include <string>
#include <sstream>
// #include <chrono>
// #include <ctime>
#include <thread>
#include <filesystem>

#include "CppDeploy/common/logger.h"
using sample::gLogError;
using sample::gLogInfo;
using sample::gLogger;
using sample::gLogVerbose;
using sample::gLogWarning;

namespace fs = std::filesystem;


#if DO_EXHIBITION
#define	SHOW(x)	
#define	ERR(x)
#else
#define	SHOW(x)	{ (void)printf x ; (void)fflush(stdout); }
#define	ERR(x)	{ SHOW(("ERR: ")); SHOW(x); }
#endif // DO_EXHIBITION
void LDBdisplay(char *format, ...);

bool create_directories(const std::string& path, mode_t mode = 0755);
std::string getTimeString(); // not thread safely
std::string format_time_safely(const std::chrono::system_clock::time_point& tp);
bool writeBin(const std::string& filename, char* data, uint32_t len);
std::string get_executable_directory();
void copy_file(const std::string& dest_path, const std::string& src_path);
bool moveFileCrossFS(const fs::path& source, const fs::path& target);
void copy_directory(const std::string& src_dir, const std::string& dest_dir);
bool remove_directory(const char* path);
bool move_dir(std::string& new_dir, std::string& old_dir);
bool set_policy_priority(int policy, int priority);
bool set_mainthread_cpu(int core_id);
void set_thread_affinity(std::thread& t, unsigned int cpu_id);
std::string getExecutableDirectory();

#endif // __UTILS_H__