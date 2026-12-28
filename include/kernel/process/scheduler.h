#pragma once

#include <kernel/process/process.h>

static constexpr int MAX_PROCESS_COUNT = 16;

class ProcessScheduler {
    public:
        virtual ~ProcessScheduler() = default;
        bool publish(Process *p);
        void dispatch_first();
        void schedule(UserContext &frame);

        Process *current() const { return current_process; }
    protected:
        // 具体调度器只管理 READY 队列
        virtual void enqueue_ready(Process *p) = 0;
        virtual Process *take_next_ready() = 0; // 获取下一个READY的进程

    private:
        Process *current_process = nullptr;

};

void SetDefaultScheduler(ProcessScheduler *scheduler);
ProcessScheduler *GetDefaultScheduler();