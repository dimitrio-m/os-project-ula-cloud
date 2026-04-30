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
    // TODO: Castear el argumento al tipo de dato correcto.
    service_t* service = (service_t*)arg; 
    
    // TODO: Implementar la espera del proceso específico.
    // Ayuda: Revisar el uso de waitpid(pid, &status, 0).

    int status = 0; 
    pid_t res = waitpid(service->pid, &status, 0);

    if (res < 0)
    {
        perror("Error en waitpid");
        return NULL; 
    }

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

    pthread_mutex_lock(&dashboard_mutex); // Se bloquea el mutex para evitar condiciones de carrera
    
    if (WIFEXITED(status))
    {
        service->exit_status = WEXITSTATUS(status);
        if (WEXITSTATUS(status) == 0)
        {
            service->state = STATE_STOPPED;
        }
        else
        {
            service->state = STATE_CRASHED;
        }
    }
    else if (WIFSIGNALED(status))
    {
        service->exit_status = WTERMSIG(status); 
        service->state = STATE_KILLED; 
    }

    pthread_mutex_unlock(&dashboard_mutex); // Se libera el mutex para que otro hilo pueda acceder al recurso

    return NULL;
}
