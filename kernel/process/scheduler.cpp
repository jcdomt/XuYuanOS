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

void ProcessScheduler::schedule(UserContext &frame) {
    Process *cur = this->current();
    Process *next = take_next_ready();
    if (!next) {
        // 如果没有下一个进程，就把当前进程重置时间片后运行
        cur->time_slice = ORIGIN_TIME_SLICE;
        return;
    }

    // 如果存在可以被调度的进程
    // 终止当前正在运行的进程，设置为 READY
    
    cur->set_state(PROCESS_STATE_READY);
    // 保存当前进程的上下文
    arch::save_user_context(cur->context, frame);
    // 重新加入当前进程
    enqueue_ready(cur);
    // 将控制权交给下一个进程
    next->set_state(PROCESS_STATE_RUNNING);
    next->time_slice = ORIGIN_TIME_SLICE;
    this->current_process = next;
    if (cur->get_uroot() != next->get_uroot()) {
        arch::switch_user_address_space(next->get_uroot());
    }

    // 将新进程恢复
    arch::restore_user_context(frame, next->context);
}

void ProcessScheduler::schedule(UserContext &frame, bool check_need) {
    if (check_need && !this->need_resched) return;
    this->need_resched = false;
    this->schedule(frame);
}

void ProcessScheduler::on_tick() {
    Process *cur = this->current();
    if (!cur) return;
    cur->time_slice--;
    if (cur->time_slice <= 0) {
        // 时间片耗尽，需要重新调度
        this->need_resched = true;
    }
}


static ProcessScheduler *default_scheduler = nullptr;
void SetDefaultScheduler(ProcessScheduler *scheduler) {
    default_scheduler = scheduler;
}

ProcessScheduler *GetDefaultScheduler() {
    return default_scheduler;
}