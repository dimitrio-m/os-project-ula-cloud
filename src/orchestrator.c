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

    if (pid > 0) { // Father
        dashboard[index].pid = pid;
        dashboard[index].state = STATE_IDLE;

        return pid;
    }
    else if (pid == 0) { // Child
        // limits
        apply_resource_limits(dashboard[index].mem_limit);

        char *args[] = {dashboard[index].path, NULL};
        
        // Reemplazo de la imagen del proceso
        execvp(args[0], args);
        
        // Si execvp falla (ej. ruta incorrecta), el programa llega aquí
        perror("Error: cannot read binary archive\n");
        exit(EXIT_FAILURE);
    }
    else {
        perror("Failed to create child process");
        return -1;
    }

    return pid;
}
