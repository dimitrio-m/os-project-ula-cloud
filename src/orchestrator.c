#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <pthread.h>
#include "orchestrator.h"

/**
 * TODO: Implementar el despliegue del microservicio.
 * * Requisitos:
 * 1. Crear un nuevo proceso.
 * 2. En el proceso HIJO:
 * - Configurar las restricciones de recursos (memoria).
 * - Reemplazar la imagen del proceso por el binario del servicio.
 * 3. En el proceso PADRE:
 * - Registrar el PID y el estado inicial en el dashboard.
 * - Retornar el PID asignado.
 */
int spawn_service(int index) {
    pid_t pid = fork();

    if (pid < 0) return -1;

    else if(pid == 0)
    {
        apply_resource_limits(dashboard[index].mem_limit);
        char *args[2];
        args[0] = dashboard[index].path;
        args[1] = NULL;
        execvp(args[0], args);
        perror("Proceso Fallido");
        exit(1);
    }
    else
    {
        dashboard[index].pid = pid;
        dashboard[index].state = 1;
        
    }

    return pid; // Cambiar por el PID real
}
