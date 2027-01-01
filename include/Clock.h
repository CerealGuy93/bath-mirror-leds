#ifndef Clock_H
#define Clock_H

#include <time.h>

// Local time, set over the network by the Home Assistant task
class Clock {
    public:
        // Returns false until the time is known
        static bool read(int &hour, int &minute) {
            time_t now = time(NULL);
            if (now < 1700000000) // still counting from 1970
                return false;

            struct tm local;
            localtime_r(&now, &local);
            hour = local.tm_hour;
            minute = local.tm_min;
            return true;
        }
};

#endif
