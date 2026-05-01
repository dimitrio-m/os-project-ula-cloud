#include <stdio.h>
#include <stdlib.h>
#include <sys/resource.h>
#include <unistd.h>
#include "orchestrator.h"

void apply_resource_limits(size_t mem_limit) {
    
    struct rlimit limits;
    // Se establece un límite para prevenir que fallos de memoria
    limits.rlim_cur = (rlim_t)mem_limit;
    limits.rlim_max = (rlim_t)mem_limit;

    // Se limita la memoria virtual si el binario se intenta pasar, se rechaza la asignación (malloc) o se termina el proceso
    if(setrlimit(RLIMIT_AS, &limits) == 0) {
        printf("Límite de memoria establecido en bytes: %zu\n", mem_limit);
    }
    else
    {
        //Se usa _exit() porque se suele ejecutar en un proceso hijo y evita limpiar el buffer del padre
        perror("Error en la configuación del límite de memoria");
        _exit(EXIT_FAILURE);
    }
}
