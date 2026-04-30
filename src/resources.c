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
    
    // Casos a considerar:
    // - ¿Qué diferencia hay entre rlim_cur y rlim_max?
    // - ¿Qué sucede si el límite solicitado es menor al tamaño del propio binario?
    struct rlimit limits;
    if(mem_limit == 0)
    {
        limits.rlim_cur = DEFAULT_MEM_LIMIT;
        limits.rlim_max = DEFAULT_MEM_LIMIT;
    }
    else
    {
        limits.rlim_cur = mem_limit;
        limits.rlim_max = mem_limit;
    }

    if (setrlimit(RLIMIT_AS, &limits) < 0) 
    {
    // Si el Kernel rechaza el formulario (ej. pediste algo imposible)
    perror("El Kernel rechazó los límites");
    exit(1);
    }
}
