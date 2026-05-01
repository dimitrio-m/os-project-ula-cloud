#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <pthread.h>
#include "orchestrator.h"

int spawn_service(int index) {
    pid_t pid = fork();

    if (pid < 0) {
        
        perror("Error crítico: Falló el fork()");
        return -1;
    } 
    else if (pid == 0) {
        /* Se aplica la restricción de memoria en el proceso hijo antes de cargar el binario 
           para asegurar que el límite rija sobre el nuevo servicio. */
        apply_resource_limits(dashboard[index].mem_limit);

        char *args[] = { dashboard[index].path, NULL };

        execvp(dashboard[index].path, args);
        /* Si execvp falla, el proceso hijo debe abortarse inmediatamente 
           para evitar la duplicación accidental del flujo del orquestador. */
        perror("Error: execvp falló al intentar lanzar el servicio");
        exit(EXIT_FAILURE); 
    } 
    else {
        
        dashboard[index].pid = pid;
        dashboard[index].state = STATE_RUNNING;
        
        return pid;
    }
}