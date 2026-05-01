#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <pthread.h>
#include "orchestrator.h"

void* monitor_service(void *arg) {
    pid_t target_pid = *(pid_t*)arg; // Correcion Gemini, no es necesario definir el servicio

    int status;
    waitpid(target_pid, &status,0);

    service_state_t final_state = STATE_IDLE;
    int final_exit_status = 0;

    if (WIFEXITED(status)) {
        final_exit_status = WEXITSTATUS(status);
        // Si el exit code es 0, todo fue un éxito. Si no, algo falló internamente.
        if (final_exit_status == 0) {
            final_state = STATE_STOPPED; 
        } else {
            final_state = STATE_CRASHED;
        }
    } 
    else if (WIFSIGNALED(status)) {
        // Fue exterminado por el kernel (ej: por usar mucha memoria)
        final_exit_status = WTERMSIG(status);
        final_state = STATE_KILLED;
    }

    // 2. SECCIÓN CRÍTICA (Bloqueo, Búsqueda, Actualización y Liberación)
    
    // Solicitamos el candado. Si otro hilo lo tiene, este hilo se detiene aquí.
    pthread_mutex_lock(&dashboard_mutex);

    // Buscamos cuál es el índice de nuestro servicio en el array global
    for (int i = 0; i < num_services; ++i) {
        if (dashboard[i].pid == target_pid) { // Suponiendo que service.pid tiene el PID correcto
            dashboard[i].state = final_state;
            dashboard[i].exit_status = final_exit_status;
            break; // Salimos del bucle apenas lo encontramos por eficiencia
        }
    }

    // ¡LIBERACIÓN VITAL! Devolvemos el candado para que otros hilos puedan escribir.
    pthread_mutex_unlock(&dashboard_mutex);

    return NULL;
}
