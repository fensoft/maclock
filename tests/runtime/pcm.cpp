#include <initializer_list>
#include <cassert>
#include "minivmac/pcm_feedback.h"

int main()
{
    // One timing adjustment per second until queue enters the dead band.
    for (int initial : {0, 4096})
    {
        int depth = initial;
        for (int second = 0; second < 20; ++second)
        {
            int minimum = 17;
            for (int jitter : {0, 256, 511})
            {
                const int observation = pcm_feedback_blocks(depth + jitter, 512, 3);
                if (observation < minimum) minimum = observation;
            }
            if (minimum < 3) depth += 370;
            if (minimum > 3) depth -= 370;
        }
        assert(depth >= 512 && depth < 2048);
    }
    assert(pcm_feedback_blocks(0, 512, 3) < 3);
    assert(pcm_feedback_blocks(512, 512, 3) == 3);
    assert(pcm_feedback_blocks(2048, 512, 3) > 3);
}
