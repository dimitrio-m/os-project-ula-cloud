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
    
    struct rlimit limits; 

    if(mem_limit == 0) //Si el usuario no asiga un limite le asigno el valor por defecto 
    {
        limits.rlim_cur = DEFAULT_MEM_LIMIT;
        limits.rlim_max = DEFAULT_MEM_LIMIT;
    }
    else 
    {
        //asigno los limites de memoria
        limits.rlim_cur = mem_limit;
        limits.rlim_max = mem_limit;
    }

    if (setrlimit(RLIMIT_AS, &limits) < 0) 
    {
    // Si el Kernel rechaza el formulario 
    perror("El Kernel rechazó los límites");
    exit(1);
    }
}
