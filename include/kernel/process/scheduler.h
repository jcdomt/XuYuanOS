#pragma once

#include <kernel/process/process.h>

static constexpr int MAX_PROCESS_COUNT = 16;

class ProcessScheduler {
    public:
        virtual void init() = 0;
        virtual Process *schedule() = 0;
        virtual void add_process(Process *process);
        virtual bool remove_process(Process *process);
        virtual bool remove_process(PID_T pid);

        virtual void uninstall() = 0;
    protected:
        // 进程调度器的内部数据结构可以在子类中定义
        struct ProcessListNode {
            Process *process;
            ProcessListNode *next;
        } *process_list_head;
};

void SetDefaultScheduler(ProcessScheduler *scheduler);
ProcessScheduler *GetDefaultScheduler();