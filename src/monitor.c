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
    int cast = *((int*)arg);
    free(arg);

    pid_t pid = dashboard[cast].pid;
    int status;
    // TODO: Implementar la espera del proceso específico.
    // Ayuda: Revisar el uso de waitpid(pid, &status, 0).

    if (waitpid(pid, &status, 0) == -1) {
        perror("Error en waitpid");
        return NULL;
    }

    pthread_mutex_lock(&dashboard_mutex);
    if (WIFEXITED(status)) {
       int exit_code = WEXITSTATUS(status);
       dashboard[cast].exit_status = exit_code;
   

         if (exit_code == 0) {
              dashboard[cast].state = STATE_STOPPED;
         } else {
              dashboard[cast].state = STATE_CRASHED;
         }  
    } else if (WIFSIGNALED(status)) {
        int signal_num = WTERMSIG(status);
        
        dashboard[cast].exit_status = signal_num;
        dashboard[cast].state = STATE_KILLED;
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
     pthread_mutex_unlock(&dashboard_mutex);

    return NULL;
}
