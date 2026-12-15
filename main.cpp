#include <iostream>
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

int main() {
    interfaz::portada();
    interfaz::Config cfg = interfaz::pedirConfig();
    vista().velocidad = cfg.velocidadMs / 500.0;

    MejorAjuste bf(cfg.memMB);
    BuddySystem buddy(cfg.memMB);
    Roundrobin rr(cfg.quantumMax);
    rr.setColocacion(cfg.bestFit);
    rr.setQuantum(cfg.quantum);
    bf.conectarRoundRobin(&rr);
    buddy.conectarRoundRobin(&rr);
    rr.conectarMejorAjuste(&bf);
    rr.conectarBuddy(&buddy);

    vector<Proceso*> procesos;
    map<int, int> duracion;

    auto redibujar = [&]() {
        vector<Celda> mem = cfg.bestFit ? bf.instantanea() : buddy.instantanea();
        vector<Celda> esp = cfg.bestFit ? bf.enEspera() : buddy.enEspera();
        vector<Celda> cola = rr.colaRR();
        set<int> enEsp, enCola;

        for (size_t i = 0; i < esp.size(); ++i){
            enEsp.insert(esp[i].id);
        }

        for (size_t i = 0; i < cola.size(); ++i){
            enCola.insert(cola[i].id);
        }

        vector<interfaz::Fila> filas;

        for (size_t i = 0; i < procesos.size(); ++i) {
            Proceso* p = procesos[i];
            if (p->getTiempores() <= 0) continue;

            interfaz::Fila f;
            f.id = p->getID();
            f.tam = p->getTamano();
            f.total = duracion[f.id];
            f.rest = p->getTiempores();

            if (vista().cpuActivo && vista().cpu.id == f.id)
                f.estado = "CPU";
            else if (enCola.count(f.id))
                f.estado = "Listo";
            else if (enEsp.count(f.id))
                f.estado = "Espera";
            else
                f.estado = "Listo";

            filas.push_back(f);
        }

        interfaz::dibujar(cfg, mem, esp, cola, filas, (int)procesos.size());
    };

    vista().redibujar = redibujar;

    random_device rd;
    mt19937 gen(rd());
    uniform_int_distribution<> tamDist(1, cfg.tamMax);
    uniform_int_distribution<> tiempoDist(1, cfg.quantumMax);

    int id = 1;
    detener = false;

    cout << "\033[2J\033[?25l";

    // Hilo para detectar cuando el usuario presiona Enter
    thread entrada([]() {
        string t;
        getline(cin, t);
        detener = true;
    });

    while (!detener) {
        int tamano = tamDist(gen);
        int tiempo = tiempoDist(gen);

        Proceso* nuevo = new Proceso(id, tamano, tiempo);
        duracion[id] = tiempo;
        procesos.push_back(nuevo);
        ++id;

        if (cfg.bestFit){
            bf.pedirMem(nuevo);
        }
        else {
            buddy.nuevoProceso(nuevo);
        }
        rr.ejecutar();
        redibujar();

        // Pausa entre iteraciones
        this_thread::sleep_for(chrono::milliseconds(cfg.velocidadMs));
    }
    
    if (entrada.joinable()) {
        entrada.join();
    }

    cout << "\033[2J\033[H\033[?25h\n\nSimulacion terminada. Procesos creados: "
         << procesos.size() << "\n";

    // Liberar memoria de los procesos restantes
    for (size_t i = 0; i < procesos.size(); i++) {
        delete procesos[i];
    }

    return 0;
}