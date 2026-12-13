#include <iostream>
#include <vector>
#include <random>
#include <string>
#include <thread>
#include <atomic>
#include <limits>
#include <chrono>
#include "Procesos.h"
#include "bestfit.h"
#include "buddysystem.h"
#include "rounrobin.h"

using namespace std;

atomic<bool> detener(false);

int configurarMemoria() {
    int opc;

    do {
        cout << "----- CONFIGURACION DE MEMORIA -----\n";
        cout << "1 MB............................. 1\n";
        cout << "4 MB............................. 2\n";
        cout << "8 MB............................. 3\n";
        cout << "Opcion: ";
        cin >> opc;

        if (opc < 1 || opc > 3) {
            cout << "Opcion no valida.\n";
        }

    } while (opc < 1 || opc > 3);

    if (opc == 1) return 1;
    if (opc == 2) return 4;

    return 8;
}

bool configurarAlgoritmo() {
    int opcion;

    do {
        cout << "----- ALGORITMO DE ASIGNACION -----\n";
        cout << "Mejor Ajuste..................... 1\n";
        cout << "Buddy System..................... 2\n";
        cout << "Opcion: ";
        cin >> opcion;

        if (opcion != 1 && opcion != 2) {
            cout << "Opcion no valida.\n";
        }

    } while (opcion != 1 && opcion != 2);

    return opcion == 1;
}

int configurarQuantum(int *max) {
    int quantum;

    cout << "Ingresa el quantum del proceso: ";
    cin >> *max;

    do {
        cout << "Ingresa el quantum del sistema: ";
        cin >> quantum;

        if (quantum < 1 || quantum > *max) {
            cout << "Quantum no valido.\n";
        }

    } while (quantum < 1 || quantum > *max);

    return quantum;
}

int configurarTam(int mem) {
    int tam;

    do {
        cout << "Ingresa el tamaño maximo de proceso(KB): ";
        cin >> tam;

        if (tam < 1 || tam > mem * 1024) {
            cout << "Tamaño no valido, debe estar entre 1 y " << mem * 1024 << " KB.\n";
        }

    } while (tam < 1 || tam > mem * 1024);

    return tam;
}


void simulacion(int mem, int tam, int max, bool alg, MejorAjuste& bf, BuddySystem& buddy, Roundrobin& rr) {

    vector<Proceso*> procesos;

    random_device rd;
    mt19937 gen(rd());

    uniform_int_distribution<> tamDist(1, tam);
    uniform_int_distribution<> tiempoDist(1, max);

    int id = 1;

    detener = false;

    cout << "\nINICIANDO SIMULACION...\n";
    cout << "Presiona ENTER para terminar la simulacion.\n\n";

    if (alg)
        bf.mostrar();
    else
        buddy.mostrarMemoria();

    // Esperar ENTER
    thread entrada([]() {
        cin.get();
        detener = true;
    });

    while (!detener) {

        cout << "\n";

        int tamano = tamDist(gen);
        int tiempo = tiempoDist(gen);

        Proceso* nuevo = new Proceso(id, tamano, tiempo);
        procesos.push_back(nuevo);
        id++;

        if (alg) {
            bf.pedirMem(nuevo);
        }
        else {
            buddy.nuevoProceso(nuevo);
        }

        bool termino = rr.ejecutar();

        if (termino) {
            this_thread::sleep_for(chrono::milliseconds(500));
            continue;
        }

        this_thread::sleep_for(chrono::milliseconds(500));
    }

    if (entrada.joinable()) {
        entrada.join();
    }

    for (int i = 0; i < procesos.size(); i++) {
        delete procesos[i];
    }
}

int main() {

    int maxquantum;

    int mem = configurarMemoria();
    bool algoritmo = configurarAlgoritmo();
    int maximo = configurarTam(mem);
    int quantum = configurarQuantum(&maxquantum);

    MejorAjuste bf(mem);
    BuddySystem buddy(mem);
    Roundrobin rr(1000);

    rr.setColocacion(algoritmo);
    rr.setQuantum(quantum);

    bf.conectarRoundRobin(&rr);
    buddy.conectarRoundRobin(&rr);

    rr.conectarMejorAjuste(&bf);
    rr.conectarBuddy(&buddy);

    // Limpiar el ENTER pendiente de la configuracion
    cin.ignore(numeric_limits<streamsize>::max(), '\n');

    simulacion(mem, maximo, maxquantum, algoritmo, bf, buddy, rr);

    return 0;
}