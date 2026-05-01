#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <pthread.h>
#include "orchestrator.h"

/**
 * TODO: Implementar la rutina del hilo monitor (Watchdog).
 * * Requisitos:
 * 1. Recuperar la estructura del servicio desde el argumento 'arg'.
 * 2. Utilizar 'waitpid' de forma BLOQUEANTE para esperar al proceso hijo.
 * 3. Analizar el estado de terminación (éxito, error o señal del sistema).
 * 4. Actualizar el Dashboard Global de forma SEGURA (evitar condiciones de carrera).
 */

void* monitor_service(void *arg) {
    
    // Cast para obtener el puntero al servicio
    service_t *service = (service_t *)arg;
    int status;

    // Esperar a que termine el proceso hijo
    if (waitpid(service->pid, &status, 0) == -1) {
        perror("Error en waitpid");
        return NULL;
    }

    
    service_state_t new_state;
    int exit_info;

    // Analizar cómo terminó el proceso
    if (WIFEXITED(status)) {
        int exit_code = WEXITSTATUS(status);
        exit_info = exit_code;

        // Termino de forma normal
        if (exit_code == 0) {
            new_state = STATE_STOPPED;
        } else {
            // Terminó con error
            new_state = STATE_CRASHED;
        }

    } else if (WIFSIGNALED(status)) {
        // Terminó por señal
        int sig = WTERMSIG(status);
        exit_info = sig;
        new_state = STATE_KILLED;
    } else {
        // Caso inesperado
        exit_info = -1;
        new_state = STATE_CRASHED;
    }

    // Proteger acceso al dashboard
    pthread_mutex_lock(&dashboard_mutex);

    // Actualizar estado global
    service->state = new_state;
    service->exit_status = exit_info;

    pthread_mutex_unlock(&dashboard_mutex);

    // Mostrar resultado 
    if (new_state == STATE_STOPPED) {
        printf("[Monitor] Servicio %s finalizó con éxito (0).\n", service->name);
    } 
    else if (new_state == STATE_CRASHED) {
        printf("[Monitor] Servicio %s falló con código %d.\n", service->name, exit_info);
    } 
    else if (new_state == STATE_KILLED) {
        printf("[Monitor] Servicio %s muerto por señal %d.\n", service->name, exit_info);
    }

    return NULL;
}
