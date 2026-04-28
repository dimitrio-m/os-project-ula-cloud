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
void apply_resource_limits(size_t mem_limit) {
    // TODO: Configurar la estructura rlimit y ejecutar la syscall.
    
    struct rlimit limit;

    // Aquí se definen los límites para el espacio de direccionamiento virtual
    limit.rlim_cur = mem_limit; 
    limit.rlim_max = mem_limit; 

    if (setrlimit(RLIMIT_AS, &limit) == -1)
    {
        perror("Error al intentar establecer el límite");
        exit(EXIT_FAILURE);
    }

    // Casos a considerar:
    // - ¿Qué diferencia hay entre rlim_cur y rlim_max?
    // - ¿Qué sucede si el límite solicitado es menor al tamaño del propio binario?
}
