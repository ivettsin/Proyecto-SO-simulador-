
#include <iostream>
#include "Procesos.h"
#include "buddysystem.h"
#include "rounrobin.h"
#include "bestfit.h"

using namespace std;

int main() {

    // Crear procesos 
    Proceso p1(1, 20, 15);
    Proceso p2(2, 30, 10);
    Proceso p3(3, 16, 20);
    Proceso p4(4, 40, 8);
    Proceso p5(5, 24, 12);

    // Crear administradores 
    BuddySystem buddy(1);
    MejorAjuste bf(1);

    // Crear planificador 
    Roundrobin rr(10);


    // Seleccionar algoritmo
    bool colocacion = true; 

    // Conectar Round Robin
    if (colocacion) {
        bf.conectarRoundRobin(&rr);
        rr.conectarMejorAjuste(&bf);
        rr.setColocacion(true);
    }
    else {
        buddy.conectarRoundRobin(&rr);
        rr.conectarBuddy(&buddy);
        rr.setColocacion(false);
    }

    // Establecer quantum
    rr.setQuantum(5);

    // Enviar procesos al algoritmo seleccionado
    if (colocacion) {
        bf.nuevoProceso(&p1);
        bf.nuevoProceso(&p2);
        bf.nuevoProceso(&p3);
        bf.nuevoProceso(&p4);
        bf.nuevoProceso(&p5);

        bf.mostrar();
        bf.asignarMemoria();
    }
    else {
        buddy.nuevoProceso(&p1);
        buddy.nuevoProceso(&p2);
        buddy.nuevoProceso(&p3);
        buddy.nuevoProceso(&p4);
        buddy.nuevoProceso(&p5);

        buddy.mostrarMemoria();
        buddy.asignarMemoria();
    }

    // Simular Round Robin
    for (int i = 0; i < 15; i++) {
        rr.ejecutar();

        if (colocacion) {
            bf.mostrar();
        }
        else {
            buddy.mostrarMemoria();
        }
    }

    return 0;
}
