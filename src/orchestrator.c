#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <pthread.h>
#include "orchestrator.h"

int spawn_service(int index) {
    // Evita accesos fuera de memoria
    if(index < 0 || index >= MAX_SERVICES) {
        perror("Índice no válido");
        exit(EXIT_FAILURE);
    }

    pthread_mutex_lock(&dashboard_mutex);
    pid_t pid;
    pid = fork();
    
    if(pid < 0) {
        pthread_mutex_unlock(&dashboard_mutex);
        perror("Error al crear el fork");
        exit(EXIT_FAILURE);
    }
    else if(pid == 0) {
        // Se libera para no bloquear otros hilos en el nuevo proceso
        pthread_mutex_unlock(&dashboard_mutex);
        // Configuración de las restricciones de recursos mediante apply_resource_limits para que opere dentro de estas restricciones de memoria
        if (dashboard[index].mem_limit == 0) {
            apply_resource_limits(DEFAULT_MEM_LIMIT);
        }
        else {
            apply_resource_limits(dashboard[index].mem_limit);
        }
        // Reemplaza la imagen del proceso por el binario del servicio
        execl(dashboard[index].path, dashboard[index].name, NULL);
        // Esto se va a ejecutar si el execl falla: si la imagen del binario no pudo cargarse en memoria
        perror("Error - no se pudo ejecutar el binario");
        //Se usa _exit() porque se ejecuta en un proceso hijo y evita limpiar el buffer del padre
        _exit(EXIT_FAILURE);
    }
    else {
        // Registro del PID y del estado inicial en el dashboard para llevar registro del proceso
        dashboard[index].pid = pid;
        dashboard[index].state = STATE_RUNNING;
        pthread_mutex_unlock(&dashboard_mutex);

        return pid;
    }
}
