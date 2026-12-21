#include <kernel/process/scheduler.h>

void ProcessScheduler::add_process(Process *process) {
    // 将进程添加到调度器中
    // 本父类提供一个最简易的实现，子类可以根据需要重写此方法
    ProcessListNode *new_node = new ProcessListNode();
    new_node->process = process;
    new_node->next = nullptr;
    if (process_list_head == nullptr) {
        process_list_head = new_node;
    } else {
        ProcessListNode *current = process_list_head;
        while (current->next != nullptr) {
            current = current->next;
        }
        current->next = new_node;
    }
}

bool ProcessScheduler::remove_process(Process *process) {
    // 从调度器中移除指定进程
    return this->remove_process(process->get_pid());
}

bool ProcessScheduler::remove_process(PID_T pid) {
    // 从调度器中移除指定 PID 的进程
    ProcessListNode *current = process_list_head;
    ProcessListNode *prev = nullptr;
    while (current != nullptr) {
        if (current->process->get_pid() == pid) {
            if (prev == nullptr) {
                process_list_head = current->next;
            } else {
                prev->next = current->next;
            }
            delete current;
            return true; // 成功移除
        }
        prev = current;
        current = current->next;
    }
    return false; // 未找到指定 PID 的进程
}

static ProcessScheduler *default_scheduler = nullptr;
void SetDefaultScheduler(ProcessScheduler *scheduler) {
    if (default_scheduler) {
        default_scheduler->uninstall();
    }
    scheduler->init();
    default_scheduler = scheduler;
}

ProcessScheduler *GetDefaultScheduler() {
    return default_scheduler;
}