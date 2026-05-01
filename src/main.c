#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <signal.h>
#include <sys/wait.h>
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

void print_dashboard() {
    clear_screen();
    printf("==============================================================\n");
    printf("                ULA-CLOUD MONITORING DASHBOARD               \n");
    printf("==============================================================\n");
    printf("%-15s %-10s %-15s %-10s\n", "SERVICIO", "PID", "ESTADO", "EXIT/SIG");
    printf("--------------------------------------------------------------\n");

    // Copia local del dashboard que minimiza el tiempo de bloqueo del mutex
    service_t dashboard_copy[MAX_SERVICES];

    pthread_mutex_lock(&dashboard_mutex);
    for(int i = 0; i < num_services; i++) {
        if(dashboard[i].state == STATE_IDLE || dashboard[i].state == STATE_RUNNING) {
            dashboard[i].exit_status = 0;
        }
        dashboard_copy[i] = dashboard[i];
    }
    pthread_mutex_unlock(&dashboard_mutex);

    for(int i = 0; i < num_services; i++) {
        char* text;
        switch(dashboard_copy[i].state) {
            case STATE_IDLE:
                text = "PENDING";
                break;
            case STATE_RUNNING:
                text = "RUNNING";
                break;
            case STATE_CRASHED:
                text = "FAILED";
                break;
            case STATE_KILLED:
                text = "ABORTED";
                break;
            case STATE_STOPPED:
                text = "COMPLETED";
                break;
            default:
                text = "UNKNOWN";
                break;
        }
        if(dashboard_copy[i].state == STATE_RUNNING) {
            printf("%-15s %-10d %-15s -\n", dashboard_copy[i].name, dashboard_copy[i].pid, text);
        }
        else {
            printf("%-15s %-10d %-15s %-10d\n", dashboard_copy[i].name, dashboard_copy[i].pid, text, dashboard_copy[i].exit_status);
        }
    } 
    printf("==============================================================\n");
}

void handle_shutdown(int sig) {
    printf("\n[ULA-Cloud] Iniciando secuencia de apagado...\n");
    
    (void)sig;

    for(int i = 0; i < num_services; i++) {
        // Si existe un PID válido
        if(dashboard[i].pid > 0) {
            // Se envía SIGTERM al proceso hijo para que finalice y no se corte de golpe
            kill(dashboard[i].pid, SIGTERM);
            // Espera a que el hijo termine antes de continuar
            pthread_join(dashboard[i].monitor_thread, NULL);
        }
    }

    while(wait(NULL) > 0);
    // Elimina el mutex para dejar el sistema limpio
    pthread_mutex_destroy(&dashboard_mutex);
    exit(0);
}

int main(int argc, char *argv[]) {
    (void)argc;
    (void)argv;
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
        // Despliega el microservicio y captura el PID para la gestión del ciclo de vida del proceso
        int pid = spawn_service(i);

        if(pid > 0) {
            // Se crea un hilo Watchdog para monitorear cada proceso hijo y evitar el bloqueo del flujo del orquestador
            if(pthread_create(&dashboard[i].monitor_thread, NULL, monitor_service, &dashboard[i])) {
                perror("Error al crear el hilo monitor");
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
