#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <pthread.h>
#include "orchestrator.h"

void* monitor_service(void *arg) {
    service_t *service = (service_t *)arg;

    pthread_mutex_lock(&dashboard_mutex);
    pid_t pid = service->pid;
    pthread_mutex_unlock(&dashboard_mutex);
    // Evita el bloqueo si el proceso no fue creado correctamente
    if(pid <= 0) {
        return NULL;
    }

    // Bloquea el hilo monitor hasta que se notifique un cambio de estado en el hijo
    // El hilo se queda dormido hasta que el proceso termine, se muera o falle
    int status;
    waitpid(pid, &status, 0);
    pthread_mutex_lock(&dashboard_mutex);

    // Clasifica el estado según si terminó o fue interrumpido 
    if(WIFEXITED(status)) {
        
        int exit_code = WEXITSTATUS(status);
        
        if(exit_code == 0) {
            service->state = STATE_STOPPED;
        }
        else {
            service->state = STATE_CRASHED;
        }
        service->exit_status = exit_code;
    }
    else {
        service->state = STATE_KILLED;
        if(WIFSIGNALED(status))
        {
            service->exit_status = WTERMSIG(status);
        }
        else
        {
            service->exit_status = -1;
        } 
    }
    
    pthread_mutex_unlock(&dashboard_mutex);

    return NULL;
}
