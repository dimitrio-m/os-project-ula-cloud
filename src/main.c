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

    pthread_mutex_lock(&dashboard_mutex); //Bloqueo mutex

    for (int i = 0; i < num_services; i++) {

        char estado_str[20];
        switch (dashboard[i].state) {
            case STATE_IDLE:    strcpy(estado_str, "IDLE"); break;
            case STATE_RUNNING: strcpy(estado_str, "RUNNING"); break;
            case STATE_CRASHED: strcpy(estado_str, "CRASHED"); break;
            case STATE_KILLED:  strcpy(estado_str, "KILLED"); break;
            case STATE_STOPPED: strcpy(estado_str, "STOPPED"); break;
            default:            strcpy(estado_str, "UNKNOWN"); break;
        }


        printf("%-15s %-10d %-15s %-10d\n", 
               dashboard[i].name, 
               dashboard[i].pid, 
               estado_str, 
               dashboard[i].exit_status);
    }

    // Liberamos el mutex
    pthread_mutex_unlock(&dashboard_mutex);





    printf("==============================================================\n");
}

/**
 * TODO: Gestión de finalización del orquestador.
 * Implementar una estrategia para evitar la proliferación de procesos huérfanos.
 */
void handle_shutdown(int sig) {


    // TODO: Notificar y limpiar recursos de procesos hijos.
    pthread_mutex_lock(&dashboard_mutex);

    switch(sig){

        case SIGINT:

         printf("\nApagando...\n");
        for (int i = 0; i < num_services; i++)
        {
            if (dashboard[i].state == STATE_RUNNING)
            {
                printf("Enviando SIGTERM a %s (PID: %d)...\n", dashboard[i].name, dashboard[i].pid);

                kill(dashboard[i].pid, SIGTERM);
            }
            
        }

        pthread_mutex_unlock(&dashboard_mutex);
        sleep(1);
        printf("Sistema Apagado\n");
        exit(0);
        break;
    

        case SIGTSTP:

            printf("\n\nSistema Pausado\n");
            printf("Para salir  Usa Ctrl+C si deseas salir.\n");
            
            fflush(stdout);
            sleep(2);

            pthread_mutex_unlock(&dashboard_mutex);
        break;

    }
}

int main(int argc, char *argv[]) {
    (void) argc;
    (void) argv;

    // 1. Inicialización de mecanismos de sincronización
    if (pthread_mutex_init(&dashboard_mutex, NULL) != 0) {
        perror("Error inicializando mutex");
        return 1;
    }

    // 2. Captura de interrupciones del sistema
    signal(SIGINT, handle_shutdown);
    //Agregante el Cntrl Z
    signal(SIGTSTP, handle_shutdown);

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
        int pid = spawn_service(i);
        if (pid < 0) {
            printf("Error spawn service EN MAIN '%s'\n", dashboard[i].name);
            
        } else if(pid > 0){
            int *arg_index = malloc(sizeof(int));
            *arg_index = i;
            
            if (pthread_create(&dashboard[i].monitor_thread, NULL, monitor_service, arg_index) != 0) {
                perror("Error creando el hilo monitor");
            }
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
