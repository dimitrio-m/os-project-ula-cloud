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
// Rutina del hilo monitor (Watchdog)
void* monitor_service(void *arg) {
    // Se recupera la estructura del servicio desde el argumento 'arg'
    service_t *service = (service_t *)arg;
    // Se obtiene el PID
    pthread_mutex_lock(&dashboard_mutex);
    pid_t pid = service->pid;
    pthread_mutex_unlock(&dashboard_mutex);
    // El hilo no tiene nada que vigilar
    if(pid <= 0) {
        return NULL;
    }

    // Se utiliza 'waitpid' de forma BLOQUEANTE para esperar al proceso hijo
    // El hilo se queda dormido hasta que el proceso termine, se muera o falle
    int status;
    waitpid(pid, &status, 0);
    pthread_mutex_lock(&dashboard_mutex);

    // ¿Terminó normalmente?
    if(WIFEXITED(status)) {
        // Código con el que término
        int exit_code = WEXITSTATUS(status);
        // Terminó exitosamente 
        if(exit_code == 0) {
            service->state = STATE_STOPPED;
        }
        // Terminó con error
        else {
            service->state = STATE_CRASHED;
        }
        service->exit_status = exit_code;
    }
    else {
        service->state = STATE_KILLED;
        // ¿Fue terminado por una señal (Segfault, OOM Killer)?
        if(WIFSIGNALED(status))
        {
            // Señal que causó la muerte
            service->exit_status = WTERMSIG(status);
        }
        else
        {
            service->exit_status = -1;
        } 
    }
    // Se libera el mutex para print_dashboard()
    pthread_mutex_unlock(&dashboard_mutex);

    // TODO: Castear el argumento al tipo de dato correcto.
    
    // TODO: Implementar la espera del proceso específico.
    // Ayuda: Revisar el uso de waitpid(pid, &status, 0).

    /* * Una vez que waitpid retorna, el proceso hijo ha cambiado de estado.
     * TODO: Analizar el 'status' usando las macros de sys/wait.h:
     * - WIFEXITED: ¿Terminó normalmente?
     * - WEXITSTATUS: ¿Cuál fue su código de retorno?
     * - WIFSIGNALED: ¿Fue terminado por una señal (Segfault, OOM Killer)?
     * - WTERMSIG: ¿Qué señal lo mató?
     */

    /*
     * TODO: Actualizar el dashboard global.
     * ¡CRÍTICO!: El acceso al array 'dashboard' debe estar protegido. 
     * No olvides liberar el mecanismo de sincronización al terminar.
     */

    return NULL;
}
