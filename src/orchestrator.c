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
        print("Padre\n");
    }
    else if (pid == 0) { // Child
        // limits
        apply_resource_limits(DEFAULT_MEM_LIMIT);

        char *args[] = {"../bin/logger", NULL};
        
        // Reemplazo de la imagen del proceso
        execvp(args[0], args);
        
        // Si execvp falla (ej. ruta incorrecta), el programa llega aquí
        perror("Error: cannot read binary archive\n");
        exit(EXIT_FAILURE);
    }
    else {
        printf("Failed to create child process");
    }
    

    // Casos a manejar:
    // - Error en la creación del proceso.
    // - Lógica del proceso HIJO (Setup de límites y Ejecución).
    // - Lógica del proceso PADRE (Gestión del dashboard).

    return pid; // Cambiar por el PID real
}
