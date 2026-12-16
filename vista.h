#pragma once
#include <string>
#include <deque>
#include <functional>
#include <thread>
#include <chrono>
#include <map>

using namespace std;

struct Celda {
    int inicio, tam, id, tamProc, tRes;

    Celda(int i = 0, int t = 0, int id_ = 0, int tp = 0, int tr = 0)
        : inicio(i), tam(t), id(id_), tamProc(tp), tRes(tr) {}
};

struct Resalte {
    int buscando, mejor, elegido, dividido, buddyNuevo;

    Resalte() : buscando(-1), mejor(-1), elegido(-1), dividido(-1), buddyNuevo(-1) {}
};

// Estadisticas de la ejecucion. El tiempo simulado se mide en unidades de CPU consumidas.
struct Estadisticas {
    long reloj = 0;            
    int creados = 0;           
    int admitidos = 0;         
    int atendidos = 0;         
    long sumaRetorno = 0;
    long sumaServicio = 0;
    long sumaEsperaMem = 0;
    long muestras = 0;
    double sumaOcupacion = 0;
    double maxOcupacion = 0;
    double sumaFragInterna = 0;
    int maxCola = 0;
    int maxEspera = 0;

    map<int, long> llegada;
};

struct Vista {
    deque<string> bitacora;
    Resalte resalte;
    Estadisticas est;
    Celda cpu;
    bool cpuActivo;
    double velocidad;

    function<void()> redibujar;
    function<void(int)> pausa;
    function<void(int)> muestra;

    Vista() : cpuActivo(false), velocidad(1.0) {}

    void admitido(int id) {
        est.admitidos++;
        est.sumaEsperaMem += est.reloj - est.llegada[id];
    }

    void log(const string& s) {
        bitacora.push_back(s);

        while (bitacora.size() > 6)
            bitacora.pop_front();
    }

    void anima(const Resalte& r, int ms = 300) {
        resalte = r;

        if (redibujar)
            redibujar();

        int t = (int)(ms * velocidad);

        if (pausa)
            pausa(t);
        else
            this_thread::sleep_for(chrono::milliseconds(t));

        resalte = Resalte();
    }

    void paso(const Resalte& r, const string& msg, int ms = 300) {
        log(msg);
        anima(r, ms);
    }
};

inline Vista& vista() {
    static Vista v;
    return v;
}