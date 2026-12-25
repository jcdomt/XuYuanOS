#include <arch/arch.h>
#include <kernel/process/scheduler.h>

bool ProcessScheduler::publish(Process *p) {
    // 未加载、加载失败、已 publish 的进程都不接收
    if (!p ||           // 无进程
        !p->loaded_ ||  // 进程未 load()
        p->state != PROCESS_STATE_NEW   // 进程已经被加入过了
    ) {
        return false;
    }

    p->state = PROCESS_STATE_READY;
    enqueue_ready(p);
    return true;
}

void ProcessScheduler::dispatch_first() {
    if (current_process != nullptr) {
        return;     // 已经有存在中的进程， 不能再次派发
    }

    Process *next = take_next_ready();
    if (!next) {
        return;
    }

    next->state = PROCESS_STATE_RUNNING;
    this->current_process = next;

    // arch::enter_user_mode(next->get_uroot(), next->get_entry_point(), next->stack_pointer);
    arch::enter_user_context(next->context, next->get_uroot());
}


static ProcessScheduler *default_scheduler = nullptr;
void SetDefaultScheduler(ProcessScheduler *scheduler) {
    default_scheduler = scheduler;
}

ProcessScheduler *GetDefaultScheduler() {
    return default_scheduler;
}