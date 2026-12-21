#pragma once

#include <kernel/process/scheduler.h>

// 抢占式调度器
class PreemptiveScheduler : public ProcessScheduler {
    public:
        void init() override;
        Process *schedule() override;
        void uninstall() override;
    private:
        ProcessListNode *process_list_current = nullptr; // 当前正在运行的进程节点
};