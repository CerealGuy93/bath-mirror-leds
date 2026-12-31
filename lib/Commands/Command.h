#ifndef LedCommand_H
#define LedCommand_H

#include <StaticStuff.h>

class Command {
    public:
        bool repeat = false;

        Command(void(*onFinish)(), bool repeat, int tickMs = 1000, int ticksTotal = 100) {
            this->onFinish = onFinish;
            this->repeat = repeat;
            this->currentTick = 0;
            this->tickMs = tickMs;
            this->ticksTotal = ticksTotal;

            this->lastCalled = millis() - tickMs; // first tick is due immediately
        }

        virtual ~Command() {}

        void Execute() {
            if (millis() - lastCalled >= this->tickMs) {
                lastCalled += this->tickMs; // not millis(), so timers do not drift

                if (this->currentTick > this->ticksTotal)
                    this->currentTick = 0;
                else
                    this->currentTick++;

                    
                Update(this->currentTick);
            }
        }

        void Reset() {
            this->currentTick = 0;
        }

        virtual void OnInit() {}

        // While true, the mirror does not switch off due to inactivity
        virtual bool KeepsAwake() { return false; }

        virtual int RemainingSeconds() { return 0; }

        // Greater than 0 for timers
        virtual int TotalSeconds() { return 0; }
    protected:
        virtual void Update(int percent) {}

        void Finish() {
            if (this->onFinish)
                this->onFinish();
        }

        int ticksTotal;
        int currentTick;
        unsigned long tickMs;

    private:
        void(*onFinish)();
        unsigned long lastCalled;
};

#endif