#include "Platform/global.h"
#include "Platform/init.h"

memory_t memory = {0};

int main(int argc, char **argv)
{
    init(&memory, argc, argv);

    while(memory.is_running) {
        begin_frame(&memory);

        update_and_render(&memory);

        end_frame(&memory);
    }

    shutdown(&memory);

    return 0;
}
