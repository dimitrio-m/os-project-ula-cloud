#include <stdio.h>
#include <stdlib.h>
#include <sys/resource.h>
#include "orchestrator.h"

void apply_resource_limits(size_t mem_limit) {
    struct rlimit limit;

    limit.rlim_cur = mem_limit;
    limit.rlim_max = mem_limit;
    
    /* Se restringe RLIMIT_AS (Virtual Address Space) para garantizar que los fallos 
       de segmentación o fugas de memoria en los hijos no afecten la estabilidad del SO. */
    if (setrlimit(RLIMIT_AS, &limit) != 0) {
        perror("Error crítico: No se pudo aplicar la jaula de memoria");

        exit(EXIT_FAILURE);
    }
}