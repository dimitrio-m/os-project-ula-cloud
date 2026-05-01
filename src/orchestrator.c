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
    pid_t pid = fork(); // creo el proceso hijo 

    if (pid < 0) return -1; // si pid es menos que 0 quiere decir que el fork fallo 

    //Verifico si estoy en el proceso hijo o en el padre 
    else if(pid == 0)  
    {
        //Si estoy en el proceso hijo le impongo los limites de memoria y ejecuto execvp 
        apply_resource_limits(dashboard[index].mem_limit);
        char *args[2];
        args[0] = dashboard[index].path;
        args[1] = NULL;
        execvp(args[0], args);
        perror("Proceso Fallido");
        exit(1);
    }
    else 
    {
        //Si estoy en proceso padre indexo el pid y cambio el estado a running 
       pthread_mutex_lock(&dashboard_mutex);

        dashboard[index].pid = pid;
        dashboard[index].state = STATE_RUNNING;

        pthread_mutex_unlock(&dashboard_mutex);
        
    }

    return pid; 
}
