#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <signal.h>
#include "orchestrator.h"


service_t dashboard[MAX_SERVICES];
int num_services = 0;
pthread_mutex_t dashboard_mutex;


void clear_screen() {
    printf("\033[H\033[J");
}


void print_dashboard() {
    clear_screen();
    printf("==============================================================\n");
    printf("                ULA-CLOUD MONITORING DASHBOARD               \n");
    printf("==============================================================\n");
    printf("%-15s %-10s %-15s %-10s\n", "SERVICIO", "PID", "ESTADO", "EXIT/SIG");
    printf("--------------------------------------------------------------\n");

    /* Bloqueo en lectura para evitar renderizar datos inconsistentes si un hilo 
       actualiza el estado exactamente durante el ciclo for. */
    pthread_mutex_lock(&dashboard_mutex);
    
    for (int i = 0; i < num_services; i++) {
        char state_str[20];
        
        switch(dashboard[i].state) {
            case STATE_IDLE: strcpy(state_str, "IDLE"); break;
            case STATE_RUNNING: strcpy(state_str, "RUNNING"); break;
            case STATE_CRASHED: strcpy(state_str, "CRASHED"); break;
            case STATE_KILLED: strcpy(state_str, "KILLED"); break;
            case STATE_STOPPED: strcpy(state_str, "STOPPED"); break;
        }
        
        printf("%-15s %-10d %-15s %-10d\n", 
               dashboard[i].name, dashboard[i].pid, state_str, dashboard[i].exit_status);
    }
    
    pthread_mutex_unlock(&dashboard_mutex);

    printf("==============================================================\n");
}

void handle_shutdown(int sig) {

    (void)sig; 
    
    printf("\n[ULA-Cloud] Iniciando secuencia de apagado...\n");
    
    /* Propagación de señal SIGTERM para forzar un cierre limpio de los servicios 
       en ejecución y evitar dejar procesos huérfanos/zombie en el sistema. */
    for (int i = 0; i < num_services; i++) {
        if (dashboard[i].state == STATE_RUNNING && dashboard[i].pid > 0) {
            printf("Terminando proceso %s (PID: %d)...\n", dashboard[i].name, dashboard[i].pid);
            kill(dashboard[i].pid, SIGTERM);
        }
    }
    
    sleep(1);
    
    pthread_mutex_destroy(&dashboard_mutex);
    
    printf("[ULA-Cloud] Apagado completado. ¡Hasta luego!\n");
    exit(0);
}

int main(int argc, char *argv[]) {

    (void)argc;
    (void)argv;

    if (pthread_mutex_init(&dashboard_mutex, NULL) != 0) {
        perror("Error inicializando mutex");
        return 1;
    }

    signal(SIGINT, handle_shutdown);

    num_services = 3;
    
    strcpy(dashboard[0].name, "Logger");
    strcpy(dashboard[0].path, "./bin/logger");
    dashboard[0].mem_limit = DEFAULT_MEM_LIMIT;
    dashboard[0].state = STATE_IDLE; 

    strcpy(dashboard[1].name, "Chaos");
    strcpy(dashboard[1].path, "./bin/chaos");
    dashboard[1].mem_limit = DEFAULT_MEM_LIMIT;
    dashboard[1].state = STATE_IDLE; 

    strcpy(dashboard[2].name, "Leak");
    strcpy(dashboard[2].path, "./bin/leak");
    dashboard[2].mem_limit = 20 * 1024 * 1024; 
    dashboard[2].state = STATE_IDLE;

    printf("[ULA-Cloud] Inicializando %d microservicios...\n", num_services);
    
    for (int i = 0; i < num_services; i++) {
        
        spawn_service(i);

        if (pthread_create(&dashboard[i].monitor_thread, NULL, monitor_service, &dashboard[i]) != 0) {
            perror("Error al crear el hilo watchdog");
        }
    }

    while (1) {
        print_dashboard();
        sleep(1); 
    }

    return 0;
}