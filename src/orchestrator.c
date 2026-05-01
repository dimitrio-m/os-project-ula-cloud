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
        // Esta línea crea una nueva sesión y grupo de procesos para que al cerrar el proceso padre, la señal no afecte a los procesos hijos
        // Fue sugerida por la IA para evitar el cierre descontrolado del proceso logger por la señal SIGINT, de esta manera,
        // la señal que termina el proceso es la que es enviada por handle_shutdown
        setsid(); 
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

        pthread_mutex_lock(&dashboard_mutex);

        dashboard[index].pid = pid;
        dashboard[index].state = STATE_RUNNING;

        pthread_mutex_unlock(&dashboard_mutex);
    }

    return pid;  
}
