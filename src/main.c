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

void print_dashboard() {
    clear_screen();
    printf("==============================================================\n");
    printf("                ULA-CLOUD MONITORING DASHBOARD               \n");
    printf("==============================================================\n");
    printf("%-15s %-10s %-15s %-10s\n", "SERVICIO", "PID", "ESTADO", "EXIT/SIG");
    printf("--------------------------------------------------------------\n");

    // TODO: Renderizar cada fila del dashboard con la información actualizada.
    pthread_mutex_lock(&dashboard_mutex);
    
    for (int i = 0; i < num_services; ++i) {
        
        const char *state;

        switch (dashboard[i].state) {
            case 0:
                state = "IDLE";
                break;
            case 1:
                state = "RUNNING";
                break;
            case 2:
                state = "CRASHED";
                break;
            case 3:
                state = "KILLED";
                break;
            case 4:
                state = "STOPPED";
                break;
        };

        printf("%-15s %-10d %-15s %-10d", dashboard[i].name,
                                          dashboard[i].pid,
                                          state,
                                          dashboard[i].exit_status);
        printf("\n");
    }

    pthread_mutex_unlock(&dashboard_mutex);

    printf("==============================================================\n");
}

void handle_shutdown(int sig) {
    (void)sig;
    printf("\n[ULA-Cloud] Iniciando secuencia de apagado...\n");

    for (int i = 0; i < num_services; ++i) {
        // Verificamos que el PID sea válido y que el proceso siga corriendo
        // Gemini
        if (dashboard[i].pid > 0 && dashboard[i].state == STATE_RUNNING) {
            
            printf("Deteniendo servicio %s (PID: %d)...", dashboard[i].name, dashboard[i].pid);
            
            // kill() envía una señal al sistema operativo para ese proceso en específico.
            // SIGTERM (Signal Terminate) es la forma educada de pedirle a un proceso que se cierre.
            kill(dashboard[i].pid, SIGTERM); // puede ser sig, pero sigterm cierra todo de mejor forma siempre
            printf(" Detenido!\n");
        }
    }

    sleep(1);

    clear_screen();
    print_dashboard();
    
    exit(0);
}

int main(int argc, char *argv[]) {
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
    
    for (int i = 0; i < num_services; ++i) {
        spawn_service(i);

        // Aqui se crea el hilo para el servicio xd
        if (pthread_create(&dashboard[i].monitor_thread, NULL, monitor_service, &dashboard[i].pid) != 0) {
            perror("Error al crear el hilo watchdog");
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
