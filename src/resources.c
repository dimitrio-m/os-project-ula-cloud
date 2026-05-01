#include <stdio.h>
#include <stdlib.h>
#include <sys/resource.h>
#include "orchestrator.h"

/**
 * TODO: Implementar la restricción de recursos del sistema.
 * * Requisitos:
 * 1. Definir los límites (soft y hard) para el espacio de direccionamiento virtual.
 * 2. Aplicar el límite utilizando la syscall 'setrlimit'.
 * 3. Garantizar que si la configuración falla, el proceso no continúe su ejecución.
 * * Ayuda: Revisar la constante RLIMIT_AS en la documentación de Linux.
 */
// Asegura que el micro-servicio no consuma más memoria de la permitida
void apply_resource_limits(size_t mem_limit) {
    
    struct rlimit limits;
    // Soft limit 
    limits.rlim_cur = (rlim_t)mem_limit;
    // Hard limit
    limits.rlim_max = (rlim_t)mem_limit;

    // Llamada al sistema que establece límites de recursos
    if(setrlimit(RLIMIT_AS, &limits) == 0) {
        printf("Límite de memoria establecido en bytes: %zu\n", mem_limit);
    }
    else
    {
        //Se usa _exit() porque se suele ejecutar en un proceso hijo y evita limpiar el buffer del padre
        perror("Error en la configuación del límite de memoria");
        _exit(EXIT_FAILURE);
    }
    // TODO: Configurar la estructura rlimit y ejecutar la syscall.
    
    // Casos a considerar:
    // - ¿Qué diferencia hay entre rlim_cur y rlim_max?
    // - ¿Qué sucede si el límite solicitado es menor al tamaño del propio binario?
}
