#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <pthread.h>
#include "orchestrator.h"

void* monitor_service(void *arg) {
    service_t *service = (service_t *)arg;
    int status;
    
    /* La espera bloqueante se delega a este hilo para no detener 
       el bucle principal de monitoreo del orquestador. */
    waitpid(service->pid, &status, 0);

    /* Protección de sección crítica: Exclusión mutua garantizada al escribir 
       en el dashboard global para evitar condiciones de carrera. */
    pthread_mutex_lock(&dashboard_mutex);

    if (WIFEXITED(status)) {
        service->exit_status = WEXITSTATUS(status);
        
        if (service->exit_status == 0) {
            service->state = STATE_STOPPED; 
        } else {
            service->state = STATE_CRASHED;  
        }
    } 
    else if (WIFSIGNALED(status)) {
        service->exit_status = WTERMSIG(status);
        service->state = STATE_KILLED; 
    }

    pthread_mutex_unlock(&dashboard_mutex);

    return NULL;
}
