#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <signal.h>
#include "orchestrator.h"

/* --- Variables Globales --- */
service_t dashboard[MAX_SERVICES];
int num_services = 0;
pthread_mutex_t dashboard_mutex;

/**
 * Función de utilidad para limpiar la terminal.
 */
void clear_screen() {
    printf("\033[H\033[J");
}

/**
 * TODO: Implementar la visualización del estado actual de los servicios.
 * Se debe garantizar una lectura consistente de los datos compartidos.
 */
void print_dashboard() {
    clear_screen();
    printf("==============================================================\n");
    printf("                ULA-CLOUD MONITORING DASHBOARD               \n");
    printf("==============================================================\n");
    printf("%-15s %-10s %-15s %-10s\n", "SERVICIO", "PID", "ESTADO", "EXIT/SIG");
    printf("--------------------------------------------------------------\n");

    // TODO: Renderizar cada fila del dashboard con la información actualizada.

    char* string_states[5] = {"IDLE", "RUNNING", "CRASHED", "KILLED", "STOPPED"};

    pthread_mutex_lock(&dashboard_mutex); // De esta manera se garantiza que se tienen los últimos cambios en el dashboard

    for (int i = 0; i < num_services; i++)
    {
        service_t service = dashboard[i];
        printf("%-15s %-10d %-15s %-10d\n", service.name, service.pid, string_states[service.state], service.exit_status);
    }

    pthread_mutex_unlock(&dashboard_mutex); 

    printf("==============================================================\n");
}

/**
 * TODO: Gestión de finalización del orquestador.
 * Implementar una estrategia para evitar la proliferación de procesos huérfanos.
 */
void handle_shutdown(int sig) {

    (void) sig; // Evitar warning

    printf("\n[ULA-Cloud] Iniciando secuencia de apagado...\n");
    
    // TODO: Notificar y limpiar recursos de procesos hijos.

    for (int i = 0; i < num_services; i++)
    {
        if (dashboard[i].state == STATE_RUNNING)
        {
            kill(dashboard[i].pid, SIGTERM); // Aquí se le envia la señal SIGTERM a los hijos para que finalicen su ejecución
        }
    }

    for (int i = 0; i < num_services; i++)
    {
        pthread_join(dashboard[i].monitor_thread, NULL); // Aquí se espera a que todos los hilos finalicen 
    }
    
    exit(0);
}

int main(int argc, char *argv[]) {

    // Para evitar warnings
    (void) argc;
    (void) argv; 

    // 1. Inicialización de mecanismos de sincronización
    if (pthread_mutex_init(&dashboard_mutex, NULL) != 0) {
        perror("Error inicializando mutex");
        return 1;
    }

    // 2. Captura de interrupciones del sistema
    signal(SIGINT, handle_shutdown);

    // 3. Configuración de la carga de trabajo (Servicios de prueba)
    num_services = 3;
    
    strcpy(dashboard[0].name, "Logger");
    strcpy(dashboard[0].path, "./bin/logger");
    dashboard[0].mem_limit = DEFAULT_MEM_LIMIT;

    strcpy(dashboard[1].name, "Chaos");
    strcpy(dashboard[1].path, "./bin/chaos");
    dashboard[1].mem_limit = DEFAULT_MEM_LIMIT;

    strcpy(dashboard[2].name, "Leak");
    strcpy(dashboard[2].path, "./bin/leak");
    dashboard[2].mem_limit = 20 * 1024 * 1024; // Límite de 20MB

    // 4. Activación del ecosistema
    printf("[ULA-Cloud] Inicializando %d microservicios...\n", num_services);
    
    for (int i = 0; i < num_services; i++) {
        /* * TODO: Orquestar el despliegue de servicios y su posterior 
        * monitoreo concurrente. 
        */

        int res = spawn_service(i); 

        if(res < 0)
        {
            continue; 
        }
        else
        {
            printf("%s ha sido lanzado exitosamente (PID: %d)\n", dashboard[i].name, res); 
        }

        if (pthread_create(&dashboard[i].monitor_thread, NULL, monitor_service, &dashboard[i]) != 0)
        {
            printf("Error al crear el hilo"); 
        }
    }

    // 5. Ciclo de monitoreo principal
    while (1) {
        print_dashboard();
        sleep(1); 
    }

    pthread_mutex_destroy(&dashboard_mutex);
    return 0;
}
