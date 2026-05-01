#include <stdio.h>
#include <stdlib.h>
#include <sys/resource.h>
#include "orchestrator.h"

void apply_resource_limits(size_t mem_limit) {
    struct rlimit rl; // Para RLIMITS_AS
    
    rl.rlim_cur = mem_limit;
    rl.rlim_max = mem_limit;

    if (setrlimit(RLIMIT_AS, &rl) != 0) { // Usamos RLIMIT_AS
        perror("Error: A memory limit cannot be set");
        exit(STATE_CRASHED);
    }
    
    // Casos a considerar:
    // - ¿Qué diferencia hay entre rlim_cur y rlim_max?
    // - ¿Qué sucede si el límite solicitado es menor al tamaño del propio binario?
}
