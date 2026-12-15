#pragma once

// Puente entre los algoritmos (Mejor Ajuste, Buddy, RR) y la interfaz de texto.
#include <string>
#include <deque>
#include <functional>
#include <thread>
#include <chrono>

using namespace std;

class Celda {
public:
    int inicio, tam, id, tamProc, tRes;

    Celda(int i = 0, int t = 0, int id_ = 0, int tp = 0, int tr = 0)
        : inicio(i), tam(t), id(id_), tamProc(tp), tRes(tr) {}
};

// Que bloques se resaltan
class Resalte {
public:
    int buscando;    // Revisando (amarillo)
    int mejor;       // Mejor (cian)
    int elegido;     // Bloque elegido (verde)
    int dividido;    // Buddy (cian)
    int buddyNuevo;  // Buddy: la otra mitad (cian)

    Resalte(): buscando(-1), mejor(-1), elegido(-1), dividido(-1), buddyNuevo(-1) {}
};

const int MAX_ESPERA = 5;

class Vista {
public:
    deque<string> bitacora;
    Resalte resalte;
    Celda cpu;
    bool cpuActivo;
    double velocidad;

    function<void()> redibujar;  // La registra main
    function<void(int)> pausa;

    Vista() : cpuActivo(false), velocidad(1.0) {}

    void log(const string& s) {
        bitacora.push_back(s);
        while (bitacora.size() > 80)bitacora.pop_front();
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

    // Igual que anima, pero escribe un mensaje
    void paso(const Resalte& r, const string& msg, int ms = 300) {
        log(msg);
        anima(r, ms);
    }
};

inline Vista& vista() {
    static Vista v;
    return v;
}