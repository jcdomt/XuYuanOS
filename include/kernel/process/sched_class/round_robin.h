#pragma once

#include <kernel/process/scheduler.h>

struct process_node {
    Process *process;
    process_node *next;
};

// RR调度器
class RoundRobinScheduler final : public ProcessScheduler {
    protected:
        void enqueue_ready(Process *p) override;
        Process *take_next_ready() override;
    private:
        process_node *head = nullptr;
        process_node *tail = nullptr;
};