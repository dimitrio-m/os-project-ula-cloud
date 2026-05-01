#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <pthread.h>
#include "orchestrator.h"

int spawn_service(int index) {
    pid_t pid = fork();

    if (pid > 0) {
        dashboard[index].pid = pid;
        dashboard[index].state = STATE_RUNNING; // Para indicar que se ejecuta apenas aparece

        return pid;
    }
    else if (pid == 0) {
        // pone a los hijos en su propio grupo de procesos
        // evita que se mate instantaneamente por el error en el logger.c (ia)
        setpgid(0, 0);
        
        apply_resource_limits(dashboard[index].mem_limit);

        char *args[] = {dashboard[index].path, NULL};
        
        // Reemplazo de la imagen del proceso
        execvp(args[0], args);
        
        // Si execvp falla (ej. ruta incorrecta), el programa llega aquí
        perror("Error: cannot read binary archive\n");
        exit(EXIT_FAILURE);
    }
    else {
        perror("Failed to create child process");
        return -1;
    }

    return pid;
}
