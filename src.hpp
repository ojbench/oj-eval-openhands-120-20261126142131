#include "Timer.hpp"

// Implementations for TaskNode, TimingWheel, and Timer classes declared in Timer.hpp

// TaskNode implementation - doubly linked list node (no STL containers)
void TaskNode::setTask(Task* t) {
    task = t;
}

// TimingWheel implementation - circular array of doubly-linked lists
TimingWheel::TimingWheel(size_t size, size_t interval)
    : size(size), interval(interval), current_slot(0) {
    buckets = new TaskNode*[size]();
}

TimingWheel::~TimingWheel() {
    delete[] buckets;
}

void TimingWheel::insertIntoBucket(TaskNode* node, size_t bucket_idx) {
    if (buckets[bucket_idx] == nullptr) {
        buckets[bucket_idx] = node;
        node->next = node;
        node->prev = node;
    } else {
        TaskNode* head = buckets[bucket_idx];
        TaskNode* tail = head->prev;
        tail->next = node;
        node->prev = tail;
        node->next = head;
        head->prev = node;
    }
}

void TimingWheel::removeFromBucket(TaskNode* node) {
    if (node->prev != nullptr && node->next != nullptr) {
        node->prev->next = node->next;
        node->next->prev = node->prev;
    }
    for (size_t i = 0; i < size; i++) {
        if (buckets[i] == node) {
            if (node->next == node) {
                buckets[i] = nullptr;
            } else {
                buckets[i] = node->next;
            }
            break;
        }
    }
}

void TimingWheel::addTaskNode(TaskNode* node, int delay) {
    size_t bucket_idx = (current_slot + delay - 1) % size;
    node->time = delay;
    insertIntoBucket(node, bucket_idx);
}

std::vector<Task*> TimingWheel::tick() {
    std::vector<Task*> result;
    TaskNode* head = buckets[current_slot];
    if (head != nullptr) {
        buckets[current_slot] = nullptr;
        TaskNode* curr = head;
        do {
            TaskNode* next_node = curr->next;
            result.push_back(curr->task);
            curr->next = nullptr;
            curr->prev = nullptr;
            curr = next_node;
        } while (curr != head);
    }
    current_slot = (current_slot + 1) % size;
    return result;
}

void TimingWheel::removeNode(TaskNode* node) {
    removeFromBucket(node);
}


// Timer implementation - three cascading timing wheels
Timer::Timer() {
    seconds_wheel = new TimingWheel(16, 1);
    minutes_wheel = new TimingWheel(16, 16);
    hours_wheel = new TimingWheel(16, 256);
}

Timer::~Timer() {
    delete seconds_wheel;
    delete minutes_wheel;
    delete hours_wheel;
}

void Timer::scheduleTask(TaskNode* node, int delay) {
    if (delay <= 0) delay = 1;
    if (delay < 16) {
        seconds_wheel->addTaskNode(node, delay);
    } else if (delay < 256) {
        minutes_wheel->addTaskNode(node, delay / 16);
    } else {
        hours_wheel->addTaskNode(node, delay / 256);
    }
}

TaskNode* Timer::addTask(Task* task) {
    TaskNode* node = new TaskNode();
    node->setTask(task);
    int delay = static_cast<int>(task->getFirstInterval());
    scheduleTask(node, delay);
    return node;
}

void Timer::cancelTask(TaskNode* p) {
    seconds_wheel->removeNode(p);
    minutes_wheel->removeNode(p);
    hours_wheel->removeNode(p);
    delete p;
}

std::vector<Task*> Timer::tick() {
    std::vector<Task*> result;

    // Tick the seconds wheel
    auto sec_tasks = seconds_wheel->tick();

    // If seconds wheel completed full rotation, tick minutes wheel
    if (seconds_wheel->getCurrentSlot() == 0) {
        auto min_tasks = minutes_wheel->tick();
        // If minutes wheel completed full rotation, tick hours wheel
        if (minutes_wheel->getCurrentSlot() == 0) {
            auto hour_tasks = hours_wheel->tick();
            for (auto t : hour_tasks) {
                result.push_back(t);
            }
        }
        for (auto t : min_tasks) {
            result.push_back(t);
        }
    }

    for (auto t : sec_tasks) {
        result.push_back(t);
    }

    // Re-schedule periodic tasks
    // For each task with period > 0, create a new TaskNode and schedule it
    size_t n = result.size();
    for (size_t i = 0; i < n; i++) {
        Task* t = result[i];
        if (t->getPeriod() > 0) {
            TaskNode* newNode = new TaskNode();
            newNode->setTask(t);
            scheduleTask(newNode, static_cast<int>(t->getPeriod()));
        }
    }

    return result;
}
