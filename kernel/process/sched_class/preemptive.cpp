#pragma once

#include <kernel/process/sched_class/preemptive.h>

void PreemptiveScheduler::init() {
    this->process_list_current = process_list_head;
}

Process *PreemptiveScheduler::schedule() {
    // 实现抢占式调度算法
    ProcessListNode *current = process_list_current;
    while (current != nullptr) {
        if (current->process->get_state() == PROCESS_STATE_READY) {
            process_list_current = current;
            return current->process;
        }
        current = current->next;
    }
    return nullptr; // 没有可运行的进程
}

void PreemptiveScheduler::uninstall() {
    // 清理调度器资源
    ProcessListNode *current = process_list_head;
    while (current != nullptr) {
        ProcessListNode *next = current->next;
        delete current;
        current = next;
    }
    process_list_head = nullptr;
    process_list_current = nullptr;
}