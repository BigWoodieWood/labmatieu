#include "task_fifo.hpp"
#include <unistd.h>

TaskFifo::TaskFifo(const char *name, StageShared *shared_, TScreen *screen_, int stage_, int policy, int priority, int32_t cpu) :
                                    TThread(name, shared_, policy, priority, cpu), screen(screen_), shared(shared_), stage(stage_)
    {}

TaskFifo::~TaskFifo() {}

void TaskFifo::task(void)
{
    signalStart();
    // Each task executes the full sequence in a loop
    TTemps chrono; // local to avoid concurrent access to internal buffer
    while(1)
    {
        int baseY = 2 + (stage * 2); // 2 lines per task to avoid overlap
        if(screen)
        {
            screen->dispStr(1,baseY,(char*)"Task");
            screen->dispStr(7,baseY,(int32_t)stage);
            screen->dispStr(10,baseY,(char*)":");
        }

        // 1) Display start time (left)
        if(screen) {
            screen->dispStr(13,baseY,(char*)"Start:");
            screen->dispStr(20,baseY,chrono.now());
            // clear the line (padding)
            screen->dispStr(40,baseY,(char*)"               ");
        }

    // 2) Sleep 1s
    if(screen) screen->dispStr(12,baseY+1,(char*)"End:                           ");
    if(screen) screen->dispStr(40,baseY+1,(char*)"State: Sleep1s        ");
        sleep(1);

    // 3) Double loop (no progress output)
    if(screen) screen->dispStr(40,baseY+1,(char*)"State: Busy        ");
        {
        volatile unsigned long dummy=0;
        for(int i=0;i<100000;i++)
        {
            for(int j=0;j<5000;j++)
            {
                dummy += (i ^ j);
            }
        }

        // 4) Display end time (right) then sleep 2s
            if(screen) 
            {
                    screen->dispStr(12,baseY+1,(char*)"End:");
                    screen->dispStr(17,baseY+1,chrono.now());
                    // padding to clear old remnants
                    screen->dispStr(36,baseY+1,(char*)"           ");
                }
                sleep(2);
        }
   }
}
