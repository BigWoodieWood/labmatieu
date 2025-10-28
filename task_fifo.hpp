#ifndef TASK_FIFO_HPP
#define TASK_FIFO_HPP

#include "thread.hpp"
#include "screen.hpp"
#include "temps.hpp"
// #include "sem.hpp" // not needed anymore if chain semaphores are not used

struct StageShared
    {
    TTemps chrono;
    int cycle;
    StageShared(): chrono(), cycle(0) {}
    };

class TaskFifo : public TThread
    {
    private:
        TScreen *screen;
        StageShared *shared;
        int stage; // 0..3 (stage index)
    public:
    TaskFifo(const char *name, StageShared *shared, TScreen *screen, int stage, int policy, int priority, int32_t cpu);
    ~TaskFifo();
        void task(void);
    };

#endif // TASK_FIFO_HPP
