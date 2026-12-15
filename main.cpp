#include <iostream>
#include <cstdlib>
#include <vector>
#include <random>
#include <string>
#include <thread>
#include <atomic>
#include <chrono>
#include <set>
#include <map>

#include "Procesos.h"
#include "bestfit.h"
#include "buddysystem.h"
#include "rounrobin.h"
#include "vista.h"
#include "interfaz.h"

using namespace std;

atomic<bool> detener(false);

int main(int argc, char** argv) {

    if (argc > 1) {
        double v = atof(argv[1]);

        if (v >= 0.05 && v <= 10) {
            vista().velocidad = v;
        }
    }

    // Crear la interfaz y capturar los datos
    Interfaz interfaz;

    interfaz.portada();

    Config cfg = interfaz.pedirConfig();

    MejorAjuste bf(cfg.mem);
    BuddySystem buddy(cfg.mem);
    Roundrobin rr(1000);

    rr.setColocacion(cfg.bestFit);
    rr.setQuantum(cfg.quantum);

    bf.conectarRoundRobin(&rr);
    buddy.conectarRoundRobin(&rr);

    rr.conectarMejorAjuste(&bf);
    rr.conectarBuddy(&buddy);

    vector<Proceso*> procesos;

    map<int, int> duracion;

    int id = 1;

    // dibuja la pantalla completa
    auto redibujar = [&]() {

        vector<Celda> mem = cfg.bestFit
            ? bf.instantanea()
            : buddy.instantanea();

        vector<Celda> esp = cfg.bestFit
            ? bf.enEspera()
            : buddy.enEspera();

        vector<Celda> cola = rr.colaRR();

        set<int> enEsp;
        set<int> enCola;

        for (size_t i = 0; i < esp.size(); i++) {
            enEsp.insert(esp[i].id);
        }

        for (size_t i = 0; i < cola.size(); i++) {
            enCola.insert(cola[i].id);
        }

        vector<Fila> filas;

        for (size_t i = 0; i < procesos.size(); i++) {

            Proceso* p = procesos[i];

            if (p->getTiempores() <= 0) {
                continue;
            }

            Fila f;

            f.id = p->getID();
            f.tam = p->getTamano();
            f.total = duracion[f.id];
            f.rest = p->getTiempores();

            if (vista().cpuActivo && vista().cpu.id == f.id) {
                f.estado = "CPU";
            }
            else if (enCola.count(f.id)) {
                f.estado = "Listo";
            }
            else if (enEsp.count(f.id)) {
                f.estado = "Espera";
            }
            else {
                f.estado = "Listo";
            }

            filas.push_back(f);
        }

        interfaz.dibujar(cfg, mem, esp, cola, filas, id - 1);
    };

    vista().redibujar = redibujar;

    //  Configuracion de la simulacion
    random_device rd;
    mt19937 gen(rd());

    uniform_int_distribution<> tamDist(1, cfg.tamMax);
    uniform_int_distribution<> tiempoDist(1, cfg.quantumMax);

    detener = false;

    cout << "\033[2J\033[?25l";

    // Hilo para detectar cuando el usuario presiona Enter
    thread entrada([]() {

        string t;

        getline(cin, t);

        detener = true;
    });

    // Ejecucion de la simulacion
    while (!detener) {
        size_t esperando = cfg.bestFit
            ? bf.enEspera().size()
            : buddy.enEspera().size();

        if ((int)esperando < MAX_ESPERA) {

            int tamano = tamDist(gen);
            int tiempo = tiempoDist(gen);

            Proceso* nuevo = new Proceso(id, tamano, tiempo);

            duracion[id] = tiempo;

            procesos.push_back(nuevo);

            id++;

            if (cfg.bestFit) {
                bf.pedirMem(nuevo);
            }
            else {
                buddy.nuevoProceso(nuevo);
            }
        }

        // Ejecutar Round Robin
        rr.ejecutar();

        // Eliminar los procesos que terminaron
        for (size_t i = 0; i < procesos.size();) {

            if (procesos[i]->getTiempores() <= 0) {

                duracion.erase(procesos[i]->getID());

                delete procesos[i];

                procesos.erase(procesos.begin() + i);
            }
            else {
                i++;
            }
        }

        // Actualizar la interfaz
        redibujar();

        // Pausa entre iteraciones
        this_thread::sleep_for(
            chrono::milliseconds(
                (int)(300 * vista().velocidad)
            )
        );
    }


    if (entrada.joinable()) {
        entrada.join();
    }

    // Mostrar resultados
    cout << "\033[?25h\n\n";
    cout << "Simulacion terminada. Procesos creados: " << (id - 1) << "\n";

    // Liberar memoria de los procesos restantes
    for (size_t i = 0; i < procesos.size(); i++) {
        delete procesos[i];
    }

    return 0;
}