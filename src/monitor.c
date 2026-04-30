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
    // 1. Recuperar el servicio
    service_t *service = (service_t *)arg;
    int status;

    // 2. Espera bloqueante al proceso hijo
    if (waitpid(service->pid, &status, 0) == -1) {
        perror("Error en waitpid");
        return NULL;
    }

    // Variables locales para imprimir fuera del mutex
    service_state_t new_state;
    int exit_info;

    // 3. Analizar terminación
    if (WIFEXITED(status)) {
        int exit_code = WEXITSTATUS(status);
        exit_info = exit_code;

        if (exit_code == 0) {
            new_state = STATE_STOPPED;
        } else {
            new_state = STATE_CRASHED;
        }

    } else if (WIFSIGNALED(status)) {
        int sig = WTERMSIG(status);
        exit_info = sig;
        new_state = STATE_KILLED;
    } else {
        // Caso raro (por completitud)
        exit_info = -1;
        new_state = STATE_CRASHED;
    }

    // 4. Actualizar dashboard (SECCIÓN CRÍTICA)
    pthread_mutex_lock(&dashboard_mutex);

    service->state = new_state;
    service->exit_status = exit_info;

    pthread_mutex_unlock(&dashboard_mutex);

    // 5. Logging (FUERA del mutex)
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
