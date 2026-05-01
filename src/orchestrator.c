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
// Despliega un micro-servicio creando nuevo un proceso
int spawn_service(int index) {
    // Validación de límites del arreglo
    if(index < 0 || index >= MAX_SERVICES) {
        perror("Índice no válido");
        exit(EXIT_FAILURE);
    }

    pthread_mutex_lock(&dashboard_mutex);
    pid_t pid;
    pid = fork();
    // No se pudo asignar un nuevo proceso
    if(pid < 0) {
        pthread_mutex_unlock(&dashboard_mutex);
        perror("Error al crear el fork");
        exit(EXIT_FAILURE);
    }
    else if(pid == 0) {
        // Proceso hijo
        // Hereda el estado de mutex del padre
        pthread_mutex_unlock(&dashboard_mutex);
        // Configuración de las restricciones de recursos mediante apply_resource_limits
        if (dashboard[index].mem_limit == 0) {
            apply_resource_limits(DEFAULT_MEM_LIMIT);
        }
        else {
            apply_resource_limits(dashboard[index].mem_limit);
        }
        // Reemplaza la imagen del proceso por el binario del servicio
        execl(dashboard[index].path, dashboard[index].name, NULL);
        // Esto se va a ejecutar si el execl falla
        perror("Error - no se pudo ejecutar el binario");
        _exit(EXIT_FAILURE);
    }
    else {
        // Proceso padre
        // Registro del PID y del estado inicial en el dashboard
        dashboard[index].pid = pid;
        dashboard[index].state = STATE_RUNNING;
        pthread_mutex_unlock(&dashboard_mutex);

        return pid;
    }

    // TODO: Invocar la creación del proceso hijo.

    // Casos a manejar:
    // - Error en la creación del proceso.
    // - Lógica del proceso HIJO (Setup de límites y Ejecución).
    // - Lógica del proceso PADRE (Gestión del dashboard).

    // return pid; // Cambiar por el PID real
}
