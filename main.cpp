#include <iostream>
#include <vector>
#include <random>
#include <string>
#include <thread>
#include <atomic>
#include <chrono>
#include <set>
#include <map>
#include <algorithm>

#include "Procesos.h"
#include "bestfit.h"
#include "buddysystem.h"
#include "rounrobin.h"
#include "vista.h"
#include "plataforma.h"
#include "interfaz.h"

using namespace std;

atomic<bool> detener(false);

static void correr(const interfaz::Config& cfg) {

    vista() = Vista();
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

        if (detener) return;

        vector<Celda> mem = cfg.bestFit ? bf.instantanea() : buddy.instantanea();
        vector<Celda> esp = cfg.bestFit ? bf.enEspera() : buddy.enEspera();
        vector<Celda> cola = rr.colaRR();

        set<int> enEsp, enCola;

        for (size_t i = 0; i < esp.size(); ++i)
            enEsp.insert(esp[i].id);

        for (size_t i = 0; i < cola.size(); ++i)
            enCola.insert(cola[i].id);

        const int asignando = cfg.bestFit ? bf.idEnAsignacion() : buddy.idEnAsignacion();

        map<int, int> bloqueDe;

        for (size_t i = 0; i < mem.size(); ++i)
            if (mem[i].id)
                bloqueDe[mem[i].id] = mem[i].tam;

        vector<interfaz::Fila> filas;

        for (size_t i = 0; i < procesos.size(); ++i) {

            Proceso* p = procesos[i];

            if (p->getTiempores() <= 0) continue;

            interfaz::Fila f;

            f.id = p->getID();
            f.tam = p->getTamano();
            f.tamBloque = bloqueDe.count(f.id) ? bloqueDe[f.id] : 0;
            f.total = duracion[f.id];
            f.rest = p->getTiempores();

            if (vista().cpuActivo && vista().cpu.id == f.id)
                f.estado = "CPU";
            else if (f.id == asignando)
                f.estado = "Buscando";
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

    // Estadisticas
    auto muestrear = [&](int peso) {

        vector<Celda> mem = cfg.bestFit ? bf.instantanea() : buddy.instantanea();
        vector<Celda> esp = cfg.bestFit ? bf.enEspera() : buddy.enEspera();

        int total = cfg.memMB * 1024;
        int usada = 0, frag = 0;

        for (size_t i = 0; i < mem.size(); ++i)
            if (mem[i].id) {
                usada += mem[i].tam;
                frag += mem[i].tam - mem[i].tamProc;
            }

        Estadisticas& e = vista().est;

        double oc = total ? 100.0 * usada / total : 0;

        if (oc > e.maxOcupacion)
            e.maxOcupacion = oc;

        e.maxCola = max(e.maxCola, (int)rr.colaRR().size());
        e.maxEspera = max(e.maxEspera, (int)esp.size());

        if (peso > 0) {
            e.muestras += peso;
            e.sumaOcupacion += oc * peso;
            e.sumaFragInterna += (double)frag * peso;
        }
    };

    vista().muestra = muestrear;

    // Las pausas de animacion se cortan al presionar ENTER
    vista().pausa = [](int ms) {

        for (int w = 0; w < ms && !detener; w += 25)
            this_thread::sleep_for(chrono::milliseconds(min(25, ms - w)));
    };

    random_device rd;
    mt19937 gen(rd());

    uniform_int_distribution<> tamDist(1, cfg.tamMax);
    uniform_int_distribution<> tiempoDist(1, cfg.quantumMax);

    int id = 1;

    detener = false;

    interfaz::iniciarVisor();

    thread entrada([]() {
        interfaz::leerTeclas(detener);
    });

    while (!detener) {

        int tamano = tamDist(gen);
        int tiempo = tiempoDist(gen);

        Proceso* nuevo = new Proceso(id, tamano, tiempo);

        duracion[id] = tiempo;

        vista().est.creados++;
        vista().est.llegada[id] = vista().est.reloj;

        procesos.push_back(nuevo);

        ++id;

        if (cfg.bestFit)
            bf.pedirMem(nuevo);
        else
            buddy.nuevoProceso(nuevo);

        muestrear(0);

        rr.ejecutar();

        muestrear(0);
        redibujar();

        for (int w = 0; w < cfg.velocidadMs && !detener; w += 50)
            this_thread::sleep_for(
                chrono::milliseconds(min(50, cfg.velocidadMs - w))
            );
    }

    if (entrada.joinable())
        entrada.join();

    interfaz::terminarVisor();

    for (size_t i = 0; i < procesos.size(); ++i)
        delete procesos[i];
}

int main() {

    if (!plat::inicializarConsola())
        cout << "Aviso: esta consola no acepta colores ANSI. Usa Windows Terminal (o Windows 10/11 actualizado).\n";

    interfaz::portada();

    interfaz::Config cfg = interfaz::pedirConfig();

    while (true) {

        correr(cfg);

        int op = interfaz::mostrarEstadisticas(cfg, vista().est);

        if (op == 3)
            break;

        if (op == 2)
            cfg = interfaz::pedirConfig();
    }

    cout << "\n";

    return 0;
}