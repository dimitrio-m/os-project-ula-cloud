## 🚀 Descripción del Proyecto
*¿Qué hace tu implementación de ULA-Cloud y cómo abordaste el reto de la orquestación?*

ULA-Cloud es un orquestador minimalista de microservicios que se enfoca en el monitoreo de procesos de manera concurrente. El reto de la orquestación se abordó siguiendo una lógica de varias fases: 

* Inicialmente, el orquestador crea una copia de su propio proceso usando la función fork(). Posteriormente, se realizan las configuraciones de límite de memoria para este proceso hijo utilizando la llamada al sistema setrlimit. La última fase del lanzamiento del proceso es el reemplazo de la imagen del proceso por el binario del servicio de interés. 
* El orquestador asigna un hilo a cada proceso hijo lanzado con la finalidad de monitorear su estado y esperar su culminación a través de la función waitpid. De esta manera, el orquestador puede continuar con sus labores, mientras estos hilos permanecen bloqueados a la espera del cambio de estado de cada proceso hijo.
* La información relacionada con cada proceso hijo se muestra en cada instante usando un formato de tabla. Además de información básica como el PID, la tabla muestra el estado del proceso en cada momento y su valor de retorno si ya terminó su ejecución. 
* El acceso a estructuras comunes para todos los hilos se protege usando exclusión mutua (Mutex) para evitar condiciones de carrera. 

## 🛠️ Detalles Técnicos
Marca con una `x` las funcionalidades que lograste implementar:
- [x] **Despliegue Paralelo:** Uso correcto de `fork()` y `execvp()` para los 4 servicios.
- [x] **Jaula de Memoria:** Implementación de `setrlimit` en el proceso hijo.
- [x] **Watchdog Multi-hilo:** Un hilo por servicio usando `pthread_create` y `waitpid`.
- [x] **Sincronización:** Uso de `pthread_mutex_t` para proteger el dashboard global.
- [x] **Manejo de Señales:** Limpieza de procesos hijos al recibir `SIGINT` (Ctrl+C).

## 🤖 Transparencia en el uso de IA
*¿Utilizaste herramientas de IA (ChatGPT, Claude, Github Copilot, etc.) durante el desarrollo?*
- [ ] No utilicé IA.
- [x] Sí, utilicé IA para: Entender la sintaxis, los parámetros y el uso de las diferentes funciones y llamadas al sistema que se emplearon (fork, waitpid, setrlimit…). Además, también fue usada para entender el flujo correcto del bloqueo por Mutex.

*Nota: Recuerda que durante la consulta técnica deberás ser capaz de explicar cada línea de código, independientemente de su origen.*

## 🧪 Evidencia de Pruebas
*Copia y pega aquí la salida de tu terminal donde se vea al orquestador detectando la muerte del servicio `leak.c` por límite de memoria.*

```text
[Leak] ❌ malloc() falló. Ya no puedo pedir más memoria.
[Leak] Total acumulado antes del fallo: 10 MB
==============================================================
                ULA-CLOUD MONITORING DASHBOARD               
==============================================================
SERVICIO        PID        ESTADO          EXIT/SIG  
--------------------------------------------------------------
Logger          6670       RUNNING         0         
Chaos           6672       RUNNING         0         
Leak            6674       CRASHED         1         
==============================================================