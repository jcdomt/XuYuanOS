#pragma once

#include <utils/types.h>
#include <utils/object.h>
#include <arch/user_context.h>
// #include <mutex>

#define PROCESS_LOAD_BASE 0x40000000

// 程序状态定义
enum ProcessState {
    PROCESS_STATE_STOPPED = -1, // 停止
    PROCESS_STATE_NEW = 0,      // 新创建
    PROCESS_STATE_RUNNING = 1, // 正在运行
    PROCESS_STATE_READY = 2,   // 就绪
    PROCESS_STATE_BLOCKED = 3, // 阻塞
};

// 程序格式类型定义
enum ProcessFormatType {
    PROCESS_FORMAT_ELF = 0, // ELF 格式
    PROCESS_FORMAT_BIN = 1, // 二进制格式
};

typedef U32 PID_T; // 进程 ID 类型

struct Elf64_Ehdr;
struct Elf64_Phdr;

class Process {
    public:
    private:
        PID_T pid = -1; // 进程 ID
        PID_T ppid = -1; // 父进程 ID
        ProcessState state = PROCESS_STATE_NEW; // 进程状态
        U64 uroot = 0; // 用户态页表根地址
        Object *pobj = nullptr;
        U64 stack_phys = 0; // 用户态栈空间物理内存
        U64 stack_base = 0; // 用户态栈基地址
        U64 stack_size = 0; // 用户态栈大小
        U64 stack_pointer = 0; // 用户态栈指针
        U64 entry_point = 0; // 用户态程序入口点
        ProcessFormatType format_type = PROCESS_FORMAT_ELF; // 程序格式类型

        UserContext context{}; // 调度上下文
        
        // 调度器使用
        bool loaded_ = false;
        // Process *ready_next_ = nullptr;
        // 剩余时间片
        int time_slice = 1;
        friend class ProcessScheduler;

    public:
        Process(PID_T id, PID_T parent) : pid(id), ppid(parent) {}

        static Process *create_process(PID_T parent_pid = 0);

        ProcessState set_state(ProcessState new_state) {
            ProcessState old_state = state;
            state = new_state;
            return old_state;
        }
        ProcessState get_state() const { return state; }
        PID_T get_pid() const { return pid; }
        PID_T get_ppid() const { return ppid; }
        void set_uroot(U64 root) { uroot = root; }
        U64 get_uroot() const { return uroot; }
        void set_entry_point(U64 entry) { entry_point = entry; }
        U64 get_entry_point() const { return entry_point; }
        ProcessFormatType get_format_type() const { return format_type; }
        ProcessFormatType set_format_type(ProcessFormatType type) { 
            ProcessFormatType old_type = format_type;
            format_type = type;
            return old_type;
        }

        // 开始执行程序
        bool load(U64 user_image_start, U64 user_image_end);
        // 不从 start 启动，以后都从调度器发布
        // void start();
        void exit();
        void clean();
        
    private:
        // 读入程序实体
        U64 read(U64 user_image_start, U64 user_image_end);
        // 分配栈空间
        U64 alloc_stack(U64 uroot);
        
};

