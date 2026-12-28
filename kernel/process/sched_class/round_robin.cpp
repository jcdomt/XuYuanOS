#pragma once

#include <kernel/process/sched_class/round_robin.h>



void RoundRobinScheduler::enqueue_ready(Process *p) {
    // 进入READY队列
    process_node *node = new process_node();
    node->process = p;
    node->next = nullptr;
    if (this->head == nullptr) {
        // 当队列为空时，将头节点设置为当前节点
        this->head = node;
    } else {
        this->tail->next = node;
    }
    this->tail = node;
}

Process *RoundRobinScheduler::take_next_ready() {
    if (this->head == nullptr) {
        return nullptr;
    }
    Process *p = this->head->process;
    process_node *h = this->head;
    this->head = h->next;
    delete h;

    return p;
}