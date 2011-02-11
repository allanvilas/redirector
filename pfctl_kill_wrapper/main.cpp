#include <cstdlib>
#include <iostream>
#include <unistd.h>

#define PFCTL_PATH "/sbin/pfctl"

int main(int argc, char **argv)
{
    if (argc != 2) {
        std::cerr << "Usage: kill_states <ip>\n";
        return EXIT_FAILURE;
    }
    sleep(5);
    execl(PFCTL_PATH, PFCTL_PATH, "-k", argv[1], NULL);
}
