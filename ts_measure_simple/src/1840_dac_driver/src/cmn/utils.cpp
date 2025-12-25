#include <sched.h>
#include <stdio.h>
#include <stdarg.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include <iostream>
#include <string>
#include <filesystem>
#include <sstream>
#include <chrono>
#include <ctime>
#include <fstream>
#include <dirent.h>
#include <memory.h>
#include <iomanip>
#include <algorithm>

#ifdef _WIN32
#include <Windows.h>  // Windows平台需要
#else
#include <pthread.h>  // POSIX平台需要
#include <unistd.h>
#include <limits.h>
#endif

#include "utils.h"


void LDBdisplay(char *format, ...)
/*
**	Library debug display function.
**
**	This will display progress/information/error strings from BFciLib
*/
{
va_list	val;
char	buff[1024];

	va_start(val,format);
	(void)vsprintf(buff,format,val);
	va_end(val);
	/*
	**	buff now contains the library display string
	**
	**	This function simply prints it to the console.
	*/
	(void)printf("LDB: %s\n",buff);
	(void)fflush(stdout);
}

bool set_policy_priority(int policy, int priority) {
//    int policy = SCHED_FIFO;
   struct sched_param param;
   param.sched_priority = priority;
   if (-1 == sched_setscheduler(0, policy, &param)) {
      printf("failed to set schedule policy!\n");
      return false;
   }
   return true;
}

bool set_mainthread_cpu(int core_id)
{
// 创建 CPU 集合，仅包含 CPU 2（从 0 开始编号）
    cpu_set_t cpuset;
    CPU_ZERO(&cpuset);
    CPU_SET(core_id, &cpuset);
    // printf("1\n");
    
    // 将当前线程（即主线程）绑定到 CPU 2
    if (sched_setaffinity(0, sizeof(cpu_set_t), &cpuset) == -1) {
        perror("设置 CPU 亲和性失败");
        return false;
    }
    // printf("2\n");
    
    // 验证绑定结果
    if (sched_getaffinity(0, sizeof(cpu_set_t), &cpuset) == -1) {
        perror("获取 CPU 亲和性失败");
        return false;
    }
    // printf("3\n");
    // exit(0);
    return true;
}

void set_thread_affinity(std::thread& t, unsigned int cpu_id) {
    // Linux 实现
    cpu_set_t cpuset;
    CPU_ZERO(&cpuset);
    CPU_SET(cpu_id, &cpuset);
    pthread_setaffinity_np(t.native_handle(), sizeof(cpu_set_t), &cpuset);
}

bool create_directories(const std::string& path, mode_t mode) {
    if (path.empty()) return false;

    // 处理绝对路径
    size_t pos = 0;
    if (path[0] == '/') pos = 1;

    // 逐级创建目录
    while ((pos = path.find('/', pos)) != std::string::npos) {
        std::string dir = path.substr(0, pos);
        if (dir.empty()) continue;  // 跳过根目录后的第一个斜杠

        if (mkdir(dir.c_str(), mode) != 0) {
            if (errno != EEXIST) {
                perror("mkdir failed");
                return false;
            }
        }
        pos++;
    }

    // 创建最终目录
    if (mkdir(path.c_str(), mode) != 0 && errno != EEXIST) {
        perror("mkdir failed");
        return false;
    }

    return true;
}

std::string getTimeString() {
   auto now = std::chrono::system_clock::now();
   std::time_t current_time = std::chrono::system_clock::to_time_t(now);

    // auto time_point = std::chrono::system_clock::from_time_t(t);
    auto* local_time = std::localtime(&current_time);  // 或使用 gmtime(&t) 获得UTC时间
    if (!local_time) {
        // return "";
    }
    
    char buffer[64] = {0};
    std::strftime(buffer, sizeof(buffer), "%Y%m%d_%H%M%S", local_time);

    return std::string(buffer);
}

// 线程安全的本地时间转换函数
std::tm thread_safe_localtime(const std::time_t* time_ptr) {
    std::tm result;
#ifdef _WIN32
    // Windows平台：使用localtime_s（C11标准，线程安全）
    localtime_s(&result, time_ptr);
#else
    // Linux/macOS等POSIX平台：使用localtime_r（线程安全）
    localtime_r(time_ptr, &result);
#endif
    return result;
}

// 线程安全的时间格式化函数
std::string format_time_safely(const std::chrono::system_clock::time_point& tp) {
    // 转换为秒级时间戳
    std::time_t time_tp = std::chrono::system_clock::to_time_t(tp);
    
    // 使用线程安全的本地时间转换
    std::tm local_tm = thread_safe_localtime(&time_tp);
    
    // 计算毫秒部分
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        tp - std::chrono::system_clock::from_time_t(time_tp)
    ).count();
    
    // 格式化时间字符串
    std::stringstream ss;
    ss << std::put_time(&local_tm, "%Y%m%d_%H%M%S") 
       << "_" << std::setw(3) << std::setfill('0') << ms;
       
    return ss.str();
}

bool writeBin(const std::string& filename, char* data, uint32_t len) {
    auto start = std::chrono::high_resolution_clock::now();

    FILE* fp = fopen(filename.c_str(), "wb");
    if(fp == NULL) {
        return false;
    }
    fwrite(data, sizeof(char), len, fp);
    fclose(fp);
    auto now = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> elapsed = now - start;
    std::cout << "writeBin " << filename << " time: " << elapsed.count() << " s" << std::endl;
    return true;
}

std::string get_executable_directory() {
    char buffer[1024];
    ssize_t len = readlink("/proc/self/exe", buffer, sizeof(buffer) - 1);
    if (len != -1) {
        buffer[len] = '\0';
        return std::filesystem::path(buffer).parent_path().string();
    }
    return "";  // 失败处理
}

void copy_file(const std::string& dest_path, const std::string& src_path) {
    std::ifstream src_file(src_path, std::ios::binary);
    std::ofstream dest_file(dest_path, std::ios::binary);
    dest_file << src_file.rdbuf();
}

bool moveFileCrossFS(const fs::path& source, const fs::path& target) {
    try {
        // 第一步：尝试直接 rename（同一文件系统会成功，跨系统会失败）
        fs::rename(source, target);
        return true;  // 同一文件系统移动成功
    } catch (const fs::filesystem_error& e) {
        // 第二步：若失败，尝试复制 + 删除（跨系统处理）
        // 1. 确保目标目录存在
        fs::create_directories(target.parent_path());
        // 2. 复制文件（会覆盖已存在的目标文件）
        fs::copy_file(source, target, fs::copy_options::overwrite_existing);
        // 3. 删除源文件
        fs::remove(source);
        return true;
    } catch (...) {
        // 其他错误（如权限不足、文件不存在）
        return false;
    }
}

void copy_directory(const std::string& src_dir, const std::string& dest_dir) {
    // 创建目标目录（权限与源目录一致）
    struct stat src_stat;
    stat(src_dir.c_str(), &src_stat);
    mkdir(dest_dir.c_str(), src_stat.st_mode);

    // 打开源目录
    DIR* dir = opendir(src_dir.c_str());
    if (!dir) {
        perror("opendir failed");
        return;
    }

    dirent* entry;
    while ((entry = readdir(dir)) != nullptr) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue; // 跳过当前目录和父目录
        }

        std::string src_path = src_dir + "/" + entry->d_name;
        std::string dest_path = dest_dir + "/" + entry->d_name;

        struct stat entry_stat;
        stat(src_path.c_str(), &entry_stat);

        if (S_ISDIR(entry_stat.st_mode)) {
            // 递归复制子目录
            copy_directory(src_path, dest_path);
        } else {
            // 复制文件
            copy_file(src_path, dest_path);
        }
    }

    closedir(dir);
}

bool remove_directory(const char* path) {
    DIR* dir = opendir(path);
    if (!dir) {
        perror("opendir failed");
        return false;
    }

    struct dirent* entry;
    while ((entry = readdir(dir)) != nullptr) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue; // 跳过当前目录和父目录
        }

        char sub_path[1024];
        snprintf(sub_path, sizeof(sub_path), "%s/%s", path, entry->d_name);

        struct stat stat_buf;
        if (stat(sub_path, &stat_buf) == -1) {
            perror("stat failed");
            closedir(dir);
            return false;
        }

        if (S_ISDIR(stat_buf.st_mode)) {
            // 递归删除子目录
            if (!remove_directory(sub_path)) {
                closedir(dir);
                return false;
            }
        } else {
            // 删除文件
            if (unlink(sub_path) == -1) {
                perror("unlink failed");
                closedir(dir);
                return false;
            }
        }
    }

    closedir(dir);

    // 删除空目录
    if (rmdir(path) == -1) {
        perror("rmdir failed");
        return false;
    }

    return true;
}

bool move_dir(std::string& new_dir, std::string& old_dir) {
    std::cout << "moving from " << old_dir << " to " << new_dir 
    << ", Please waiting ..." << std::endl;
    // copy_directory(grab_dir, new_dir);
    // std::string cmd = "cp -r " + grab_dir + " " + new_dir;
    std::string cmd = "mv " + old_dir + " " + new_dir;
    int result = system(cmd.c_str());
    if (result == 0) {
        std::cout << "Directory moving successfully." << std::endl;
    } else {
        std::cout << "Failed to move directory." << std::endl;
        return false;
    }
    return true;
}

// 获取当前执行文件的完整路径
std::string getExecutablePath() {
#ifdef _WIN32
    // Windows 平台实现
    char buffer[MAX_PATH] = {0};
    GetModuleFileNameA(NULL, buffer, MAX_PATH);
    return std::string(buffer);
#else
    // Linux/macOS 平台实现
    char buffer[PATH_MAX];
    ssize_t len = readlink("/proc/self/exe", buffer, sizeof(buffer) - 1);
    if (len != -1) {
        buffer[len] = '\0';
        return std::string(buffer);
    }
    return "";
#endif
}

// 从完整路径中提取目录部分
std::string getExecutableDirectory() {
    std::string path = getExecutablePath();
    if (path.empty()) {
        return "";
    }

#ifdef _WIN32
    // Windows 使用反斜杠作为路径分隔符
    size_t pos = path.find_last_of("\\/");
#else
    // Linux/macOS 使用正斜杠作为路径分隔符
    size_t pos = path.find_last_of("/");
#endif

    if (pos != std::string::npos) {
        return path.substr(0, pos);
    }
    return path;
}