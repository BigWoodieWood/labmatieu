#include "clavier.hpp"
#include <iostream>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>
#include <sched.h>
#include <string>
#include <mutex>
#include <atomic>
#include <cstring>
#include <vector>
class TPartage {
public:
    static TPartage& getInstance() {
        static TPartage instance;
        return instance;
    }
    void incrementAndPrint(const std::string& task) {
        std::lock_guard<std::mutex> lg(mtx_);
        ++counter_;
        std::cout << "[TPartage] " << task << " increments shared counter = " << counter_ << std::endl;
    }
private:
    TPartage() : counter_(0) {}
    std::mutex mtx_;
    int counter_;
};
static sem_t sem_trigger[5];
static sem_t sem_done[5];
static std::mutex cout_mtx;
static std::atomic<bool> running{true};

struct TaskArg { int id; };

void safe_print(const std::string &s) {
    std::lock_guard<std::mutex> lg(cout_mtx);
    std::cout << s << std::endl;
}

void* taskFunc(void* arg) {
    TaskArg* targ = static_cast<TaskArg*>(arg);
    int id = targ->id;
    free(targ);

    while (running.load()) {
        {
            std::string msg = "Tâche "; msg += std::to_string(id+1); msg += ": BLOQUER";
            safe_print(msg);
        }

        sem_wait(&sem_trigger[id]);
        if (!running.load()) break;

        {
            std::string msg = "Tâche "; msg += std::to_string(id+1); msg += ": EXECUTION";
            safe_print(msg);
        }

        TPartage::getInstance().incrementAndPrint("Tâche " + std::to_string(id+1));

        if (id == 0) {
            sleep(1);
        } else if (id == 1) {
            sleep(2);
            sem_post(&sem_trigger[2]);
            sem_wait(&sem_done[2]);
            sleep(2);
        } else if (id == 2) {
            sleep(2);
            sem_post(&sem_trigger[3]);
            sem_wait(&sem_done[3]);
            sleep(2);
        } else if (id == 3) {
            sleep(2);
            sem_post(&sem_trigger[4]);
            sem_wait(&sem_done[4]);
            sleep(2);
        } else if (id == 4) {
            sleep(2);
        }

        sem_post(&sem_done[id]);
    }

    sem_post(&sem_done[id]);
    return nullptr;
}

int create_realtime_thread(pthread_t &thread, void* (*start_routine)(void*), int task_index, int priority) {
    pthread_attr_t attr;
    pthread_attr_init(&attr);
    if (pthread_attr_setschedpolicy(&attr, SCHED_FIFO) != 0) {
    }
    pthread_attr_setinheritsched(&attr, PTHREAD_EXPLICIT_SCHED);
    struct sched_param param;
    param.sched_priority = priority;
    pthread_attr_setschedparam(&attr, &param);

    TaskArg* targ = (TaskArg*)malloc(sizeof(TaskArg));
    targ->id = task_index;

    int s = pthread_create(&thread, &attr, start_routine, targ);
    if (s != 0) {
        std::lock_guard<std::mutex> lg(cout_mtx);
        std::cerr << "pthread_create failed (with attrs): " << strerror(s) << ". Retrying without attrs..." << std::endl;
        pthread_attr_destroy(&attr);
        int s2 = pthread_create(&thread, nullptr, start_routine, targ);
        if (s2 != 0) {
            std::cerr << "pthread_create failed (without attrs): " << strerror(s2) << std::endl;
            free(targ);
        } else {
            s = 0;
        }
    }

    pthread_attr_destroy(&attr);
    return s;
}

int main(int argc, char *argv[])
{

    for (int i = 0; i < 5; ++i) {
        sem_init(&sem_trigger[i], 0, 0);
        sem_init(&sem_done[i], 0, 0);
    }

    pthread_t threads[5];
    int prio_base = 80;
    for (int i = 0; i < 5; ++i) {
        int prio = prio_base - (i * 5);
        if (create_realtime_thread(threads[i], taskFunc, i, prio) != 0) {
            safe_print("Warning: thread creation failed for task " + std::to_string(i+1));
        }
    }

    std::cout << "Menu:\n";
    std::cout << "1 : Déclencher la tâche 1\n";
    std::cout << "2 : Déclencher la tâche 2\n";
    std::cout << "Appuyer sur 'q' pour quitter\n";

    TClavier *clavier = TClavier::getInstance();
    int car = 0;

    while (running.load()) {
        if (clavier && clavier->kbhit()) {
            car = clavier->getch();
            if (car == '1') {
                std::cout << "Demande: déclencher tâche 1\n";
                sem_post(&sem_trigger[0]);
            } else if (car == '2') {
                std::cout << "Demande: déclencher tâche 2\n";
                sem_post(&sem_trigger[1]);
            } else if (car == 'q' || car == 'Q' || car == '*') {
                running.store(false);
                break;
            }
        }
        usleep(20000);
    }

    for (int i = 0; i < 5; ++i) {
        sem_post(&sem_trigger[i]);
        sem_post(&sem_done[i]);
    }

    for (int i = 0; i < 5; ++i) {
        pthread_join(threads[i], nullptr);
    }

    for (int i = 0; i < 5; ++i) {
        sem_destroy(&sem_trigger[i]);
        sem_destroy(&sem_done[i]);
    }

    return 0;
}
