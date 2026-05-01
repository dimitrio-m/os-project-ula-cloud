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

    pthread_mutex_lock(&dashboard_mutex);

    for (int i = 0; i < num_services; i++) 
    {
        char *state_str;
        char exit_str[32];
        switch (dashboard[i].state) {
            case STATE_IDLE:
                state_str = "IDLE";
                break;
            case STATE_RUNNING:
                state_str = "RUNNING";
                break;
            case STATE_STOPPED:
                state_str = "STOPPED";
                break;
            case STATE_CRASHED:
                state_str = "CRASHED";
                break;
            case STATE_KILLED:
                state_str = "KILLED";
                break;
            default:
                state_str = "UNKNOWN";
        }
        
        if (dashboard[i].state == STATE_RUNNING || dashboard[i].state == STATE_IDLE) {
            snprintf(exit_str, sizeof(exit_str), "-");
        } 
        else if (dashboard[i].state == STATE_KILLED) {
            snprintf(exit_str, sizeof(exit_str), "SIG %d", dashboard[i].exit_status);
        } 
        else {
            snprintf(exit_str, sizeof(exit_str), "%d", dashboard[i].exit_status);
        }


        printf("%-15s %-10d %-15s %-10d\n",
               dashboard[i].name,
               dashboard[i].pid,
               state_str,
               dashboard[i].exit_status);
    }

    pthread_mutex_unlock(&dashboard_mutex);

    printf("==============================================================\n");
}

/**
 * TODO: Gestión de finalización del orquestador.
 * Implementar una estrategia para evitar la proliferación de procesos huérfanos.
 */
void handle_shutdown(int sig) 
{
    (void)sig;  // Evita warning de parámetro no usado
    printf("\n[ULA-Cloud] Iniciando secuencia de apagado...\n");

    pthread_mutex_lock(&dashboard_mutex);

    for (int i = 0; i < num_services; i++) {
        if (dashboard[i].state == STATE_RUNNING) {
            pid_t pid = dashboard[i].pid;

            printf("[Shutdown] Terminando servicio %s (PID %d)...\n",
                   dashboard[i].name, pid);

            // Intento de terminación (les pide que terminen)
            if (kill(pid, SIGTERM) == -1) {
                perror("Error enviando SIGTERM");
            }
        }
    }

    pthread_mutex_unlock(&dashboard_mutex);

    // Esperar un poco para que terminen
    sleep(1);

    // Segunda pasada: forzar si siguen vivos
    pthread_mutex_lock(&dashboard_mutex);

    for (int i = 0; i < num_services; i++) {
        if (dashboard[i].state == STATE_RUNNING) {
            pid_t pid = dashboard[i].pid;

            printf("[Shutdown] Forzando terminación de %s (PID %d)...\n",
                   dashboard[i].name, pid);

            kill(pid, SIGKILL); //si aun no han terminado los fuerza a detenerse "los mata"
        }
    }

    pthread_mutex_unlock(&dashboard_mutex);

    printf("[ULA-Cloud] Apagado completo.\n");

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
    
    for (int i = 0; i < num_services; i++) {
        //  Lanzar el servicio
        if (spawn_service(i) < 0) 
        {
            perror("Error al lanzar servicio");
            continue;
        }

        // Crear hilo monitor
        if (pthread_create(&dashboard[i].monitor_thread, NULL, monitor_service, &dashboard[i]) != 0) 
        {
            perror("Error creando hilo monitor");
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
