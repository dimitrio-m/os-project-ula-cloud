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
    // Invocar la creación del proceso hijo.
    pid_t pid = fork();

    if (pid < 0)
    {
        // - Error en la creación del proceso.
        perror("Error al crear el proceso hijo (fork)");
        return -1;
    }
    else if (pid == 0) // Proceso hijo
    {
        // - Lógica del proceso HIJO (Setup de límites y Ejecución).
        apply_resource_limits(dashboard[index].mem_limit);
        char* args[] = {dashboard[index].name, NULL}; // Por convención, el primer argumento siempre es el nombre
        execvp(dashboard[index].path, args);

        perror("El reemplazo de la imagen del proceso falló (execvp)"); // Si la ejecución llega a esta línea, el reemplazo de la imagen falló
        exit(EXIT_FAILURE); // Se finaliza el proceso hijo con código de error
    }
    else // Proceso padre
    {
        // - Lógica del proceso PADRE (Gestión del dashboard).
        dashboard[index].pid = pid;
        dashboard[index].state = STATE_RUNNING;
    }

    return pid;  
}
