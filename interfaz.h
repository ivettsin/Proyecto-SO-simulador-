#pragma once
#include <iostream>
#include <sstream>
#include <vector>
#include <deque>
#include <string>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <climits>
#include <thread>
#include <chrono>
#include <csignal>
#include <cstring>
#include <atomic>
#include <mutex>
#include "vista.h"
#include "plataforma.h"

using namespace std;

class Interfaz {
public:
    inline static const string RST = "\033[0m";
    inline static const string NEG = "\033[1m";

    inline static const int ANCHO = 104; 
    inline static const int ALTO_PANTALLA = 18; 
    inline static const int LW = 78;
    inline static const int RW = 40;
    inline static const int COLS_MIN = 110;
    inline static const int FILAS_MIN = 36;

    inline static const int C_LIBRE = 218;
    inline static const int C_OCUPADO = 153;
    inline static const int C_COLA = 183;
    inline static const int C_BUSCA = 227; 
    inline static const int C_MEJOR = 141;
    inline static const int C_ELEGIDO = 120;
    inline static const string ROSA = "\033[38;5;205m";
    inline static const string BORDE = "\033[38;5;141m";

    inline static const int ALTO_GRAFICA = 40;

    struct Config {
        int memMB = 0;         
        int tamMax = 0;       
        int quantumMax = 0;
        int quantum = 0;
        bool bestFit = true;
        int velocidadMs = 500;
    };

    struct Fila {
        int id, tam, total, rest;
        string estado;
    };

    //utilidades de texto
    static inline int largoVisible(const string& s) {
        int n = 0;
        for (size_t i = 0; i < s.size();) {
            if (s[i] == '\033') { while (i < s.size() && s[i] != 'm') i++; i++; }
            else { if ((s[i] & 0xC0) != 0x80) n++; i++; }
        }
        return n;
    }
    static inline string rellenar(const string& s, int w) {
        return s + string(max(0, w - largoVisible(s)), ' ');
    }
    static inline string centrar(const string& s, int w) {
        int l = largoVisible(s), izq = max(0, (w - l) / 2);
        return string(izq, ' ') + s + string(max(0, w - l - izq), ' ');
    }
    static inline string recortar(const string& s, int w) {  // solo texto plano
        string o; int n = 0;
        for (size_t i = 0; i < s.size() && n < w; n++) {
            unsigned char c = s[i];
            int len = c < 0x80 ? 1 : c >= 0xF0 ? 4 : c >= 0xE0 ? 3 : 2;
            o += s.substr(i, len); i += len;
        }
        return o;
    }
    static inline string rep(const string& s, int n) {
        string r;
        for (int i = 0; i < n; i++) r += s;
        return r;
    }
    static inline string color(int bg, const string& t) {
        return "\033[48;5;" + to_string(bg) + "m\033[38;5;0m" + t + RST;
    }
    static inline void limpiar() { cout << "\033[2J\033[3J\033[H"; }

    static inline vector<string> envolver(const string& s, int w) {
        vector<string> out;
        string cur, pal;
        istringstream is(s);
        while (is >> pal) {
            if (!cur.empty() && largoVisible(cur) + 1 + largoVisible(pal) > w) {
                out.push_back(cur);
                cur = "  " + pal;
            } else {
                cur += (cur.empty() ? "" : " ") + pal;
            }
        }
        if (!cur.empty()) out.push_back(cur);
        if (out.empty()) out.push_back("");
        return out;
    }

    //cajas
    static inline vector<string> cajaV(const string& titulo, const vector<string>& ls, int W, int minInner = 0) {
        int in = W - 2;
        vector<string> o;
        string t = titulo.empty() ? "" : " " + titulo + " ";
        string top = BORDE + "┌─" + RST + NEG + ROSA + t + RST + BORDE;
        for (int i = 0; i < in - 1 - largoVisible(t); i++) top += "─";
        top += "┐" + RST;
        o.push_back(top);
        size_t n = max(ls.size(), (size_t)minInner);
        for (size_t i = 0; i < n; i++) {
            string l = i < ls.size() ? ls[i] : "";
            o.push_back(BORDE + "│" + RST + " " + rellenar(l, in - 2) + " " + BORDE + "│" + RST);
        }
        o.push_back(BORDE + "└" + rep("─", in) + "┘" + RST);
        return o;
    }

    static inline void caja(ostream& o, const string& titulo, const vector<string>& ls, int minInner = 0) {
        vector<string> v = cajaV(titulo, ls, ANCHO, minInner);
        for (size_t i = 0; i < v.size(); i++) o << v[i] << "\033[K\n";
    }

    static inline void unir(ostream& o, const vector<string>& a, int wa, const vector<string>& b, int wb) {
        size_t n = max(a.size(), b.size());
        for (size_t i = 0; i < n; i++) {
            string l = i < a.size() ? a[i] : string(wa, ' ');
            string r = i < b.size() ? b[i] : string(wb, ' ');
            o << l << " " << r << "\033[K\n";
        }
    }

    //colores de bloques
    static inline bool resaltado(int inicio, const Resalte& r) {
        return r.elegido == inicio || r.buscando == inicio || r.mejor == inicio ||
            r.dividido == inicio || r.buddyNuevo == inicio;
    }
    static inline int colorBloque(int inicio, int base, const Resalte& r) {
        if (r.elegido == inicio) return C_ELEGIDO;
        if (r.buscando == inicio) return C_BUSCA;
        if (r.mejor == inicio || r.dividido == inicio || r.buddyNuevo == inicio) return C_MEJOR;
        return base;
    }

    //pantalla de simulacion
    static inline int filasTerminal() {
        int filas = 0, cols = 0;
        if (plat::tamano(filas, cols)) return filas;
        return 50;
    }

    static inline int anchoTerminal() {
        int filas = 0, cols = 0;
        int c = plat::tamano(filas, cols) ? cols : 140;
        return max(COLS_MIN, min(260, c));
    }


    // scroll
    static inline mutex& mtxPantalla() { static mutex m; return m; }
    static inline vector<string>& frameActual() { static vector<string> f; return f; }
    static inline int& scrollOff() { static int s = 0; return s; }
    static inline bool& visorActivo() { static bool b = false; return b; }

    static inline void escribirFd(const char* s) { plat::escribir(s); }

    static inline void terminarVisor() {
        if (!visorActivo()) return;
        visorActivo() = false;
        plat::entradaNormal("\\033[?25h\\033[?1049l");
    }
    static inline void alSalirSenal(int sig) { terminarVisor(); signal(sig, SIG_DFL); raise(sig); }

    static inline void iniciarVisor() {
        plat::entradaCruda();
        visorActivo() = true;
        escribirFd("\\033[?1049h\\033[2J\\033[?25l");
        signal(SIGINT, alSalirSenal);
        signal(SIGTERM, alSalirSenal);
        atexit(terminarVisor);
    }

    static inline void pintarVisor() {
        const vector<string>& f = frameActual();
        int rows = filasTerminal();
        int vis = max(1, rows - 1);          // la ultima fila es la barra de estado
        int n = (int)f.size();
        int maxOff = max(0, n - vis);
        int& off = scrollOff();
        off = max(0, min(off, maxOff));

        ostringstream o;
        o << "\033[?2026h";
        for (int i = 0; i < vis; i++) {
            o << "\033[" << (i + 1) << ";1H";
            if (off + i < n) o << f[off + i];
            o << "\033[K";
        }
        string st = " ↑/↓ o rueda: desplazar   PgUp/PgDn: página   Inicio/Fin   ENTER: salir   |   líneas " +
                    to_string(n ? off + 1 : 0) + "-" + to_string(min(n, off + vis)) + " de " + to_string(n) + " ";
        o << "\033[" << rows << ";1H\033[7m" << rellenar(recortar(st, anchoTerminal()), anchoTerminal()) << "\033[0m\033[K";
        o << "\033[?2026l";
        cout << o.str() << flush;
    }

    static inline void moverScroll(int d) {
        lock_guard<mutex> lk(mtxPantalla());
        scrollOff() += d;
        pintarVisor();
    }
    static inline void irA(bool fin) {
        lock_guard<mutex> lk(mtxPantalla());
        scrollOff() = fin ? INT_MAX / 2 : 0;
        pintarVisor();
    }

    // Hilo de teclado 
    static inline void leerTeclas(atomic<bool>& salir) {
        while (!salir) {
            vector<plat::Ev> eventos;
            if (!plat::leerEventos(eventos, 200)) {
                salir = true;
                break;
            }
            for (plat::Ev e : eventos) {
                switch (e) {
                    case plat::Ev::Enter: salir = true; break;
                    case plat::Ev::Arriba: moverScroll(-1); break;
                    case plat::Ev::Abajo: moverScroll(1); break;
                    case plat::Ev::PgArriba: moverScroll(-max(1, filasTerminal() - 2)); break;
                    case plat::Ev::PgAbajo: moverScroll(max(1, filasTerminal() - 2)); break;
                    case plat::Ev::Inicio: irA(false); break;
                    case plat::Ev::Fin: irA(true); break;
                    case plat::Ev::RuedaArriba: moverScroll(-3); break;
                    case plat::Ev::RuedaAbajo: moverScroll(3); break;
                }
            }
        }
    }

    //grafica de barras 
    inline static const int ALTO_PANEL = 12;

    static inline vector<string> panelBarras(const vector<Celda>& mem, size_t ini, size_t fin, const Resalte& r,
                                    int W, int total, int H, int colW) {
        vector<string> out;
        const int ejeW = 8;
        const int areaW = max(10, W - ejeW);
        const int gap = 1;
        int vis = (int)(fin - ini);

        vector<int> barH(vis, 0), barBg(vis, C_LIBRE);
        vector<string> barId(vis), barTam(vis);
        for (int i = 0; i < vis; ++i) {
            const Celda& c = mem[ini + i];
            barBg[i] = colorBloque(c.inicio, c.id ? C_OCUPADO : C_LIBRE, r);
            double frac = max(0.0, min(1.0, (double)max(1, c.tam) / (double)total));
            int h = (int)lround(frac * H);
            if (c.tam > 0 && h < 1) h = 1;
            barH[i] = min(H, h);
            barId[i] = c.id ? ("P" + to_string(c.id)) : "L";
            barTam[i] = to_string(c.tam) + "K";
        }

        for (int row = H; row >= 1; --row) {
            int nivelKB = (int)lround((double)row * total / H);
            string etiquetaY;
            if (row == H || row == (H * 3) / 4 || row == H / 2 || row == H / 4 || row == 1)
                etiquetaY = to_string(nivelKB) + "K";
            string linea = rellenar(etiquetaY, ejeW - 2) + " │";
            for (int i = 0; i < vis; ++i) {
                linea += barH[i] >= row ? color(barBg[i], string(colW, ' ')) : string(colW, ' ');
                if (i + 1 < vis) linea += string(gap, ' ');
            }
            out.push_back(rellenar(linea, W));
        }
        int dibW = vis * colW + (vis > 1 ? (vis - 1) * gap : 0);
        out.push_back(rellenar(string(ejeW - 2, ' ') + " └" + rep("─", min(areaW, dibW)), W));

        string filaIds = string(ejeW, ' '), filaTams = string(ejeW, ' ');
        for (int i = 0; i < vis; ++i) {
            string idt = (int)barId[i].size() > colW && barId[i] != "L" ? barId[i].substr(1) : barId[i];
            string tmt = (int)barTam[i].size() > colW ? barTam[i].substr(0, barTam[i].size() - 1) : barTam[i];
            filaIds += centrar(recortar(idt, colW), colW);
            filaTams += centrar(recortar(tmt, colW), colW);
            if (i + 1 < vis) { filaIds += string(gap, ' '); filaTams += string(gap, ' '); }
        }
        out.push_back(rellenar(filaIds, W));
        out.push_back(rellenar(filaTams, W));
        return out;
    }

    static inline vector<string> memoriaBloques(const vector<Celda>& mem, const Resalte& r, bool /*buddy*/, int W, int total) {
        vector<string> out;
        if (W <= 0 || total <= 0) return {""};

        const int ejeW = 8;
        const int areaW = max(10, W - ejeW);
        const int gap = 1;

        if (mem.empty()) {
            for (int row = 0; row < ALTO_GRAFICA; ++row)
                out.push_back(rellenar("       │", ejeW) + string(areaW, ' '));
            out.push_back(string(ejeW - 1, ' ') + "└" + rep("─", areaW));
            out.push_back(string(ejeW, ' ') + centrar("sin bloques", areaW));
            out.push_back(string(ejeW, ' ') + string(areaW, ' '));
            return out;
        }

        const int n = (int)mem.size();
        const int colMin = 4;
        const int capacidad = max(1, (areaW + gap) / (colMin + gap));   // bloques por panel (columnas de 4)
        const int paneles = (n + capacidad - 1) / capacidad;
        const int porPanel = (n + paneles - 1) / paneles;                    // reparto parejo
        const int colW = max(colMin, (areaW - gap * (porPanel - 1)) / max(1, porPanel));
        const int H = paneles == 1 ? ALTO_GRAFICA : ALTO_PANEL;

        for (int pn = 0; pn < paneles; ++pn) {
            size_t ini = (size_t)pn * porPanel;
            size_t fin = min((size_t)n, ini + porPanel);
            if (ini >= fin) break;
            if (paneles > 1) {
                if (pn > 0) out.push_back("");
                out.push_back(rellenar(NEG + string("Bloques ") + to_string(ini + 1) + " a " + to_string(fin) +
                                    " de " + to_string(n) + RST, W));
            }
            vector<string> p = panelBarras(mem, ini, fin, r, W, total, H, colW);
            out.insert(out.end(), p.begin(), p.end());
        }
        return out;
    }

    static inline void dibujar(const Config& cfg, const vector<Celda>& mem, const vector<Celda>& espera,
                        const vector<Celda>& cola, const vector<Fila>& filas, int nProcesos) {
        const Resalte& r = vista().resalte;
        const int Wtot = anchoTerminal();
        const int WF = Wtot - 4;                

        // fila superior
        const int TL = Wtot / 2;
        const int TR = Wtot - TL - 1;
        const int WIL = TL - 4;

        int total = cfg.memMB * 1024, usada = 0;
        for (size_t i = 0; i < mem.size(); i++)
            if (mem[i].id) usada += mem[i].tam;
        int pct = total ? (int)lround(100.0 * usada / total) : 0;
        int barLen = max(10, min(30, TL - 16));
        int llenos = pct * barLen / 100;
        bool buddy = !cfg.bestFit;

        //titulo
        vector<string> tituloBox = cajaV("", {centrar(ROSA + NEG + "⋈  S I M U L A C I Ó N   D E   P L A N I F I C A C I Ó N  ⋈" + RST, WF)}, Wtot);

        vector<string> infoBox = cajaV("Algoritmo", {
            string(NEG) + (cfg.bestFit ? "Mejor Ajuste" : "Buddy System") + RST,
            "Quantum: " + to_string(cfg.quantum) + "   Memoria: " + to_string(cfg.memMB) + " MB",
            "Procesos creados: " + to_string(nProcesos),
            color(C_OCUPADO, string(llenos, ' ')) + color(C_LIBRE, string(barLen - llenos, ' ')) + " " + to_string(pct) + "%",
            "usado " + to_string(usada) + " / " + to_string(total) + " KB"}, TL);

        vector<string> esLines;
        if (espera.empty()) {
            esLines.push_back("ninguno");
        } else {
            string cur; int len = 0;
            for (size_t i = 0; i < espera.size(); i++) {
                string ch = color(C_OCUPADO, " P" + to_string(espera[i].id) + " " + to_string(espera[i].tamProc) +
                                            " KB t=" + to_string(espera[i].tRes) + " ");
                int l = largoVisible(ch);
                if (len > 0 && len + l + 1 > WIL) { esLines.push_back(cur); cur.clear(); len = 0; }
                cur += ch + " ";
                len += l + 1;
            }
            esLines.push_back(cur);
        }
        vector<string> esBox = cajaV("Proceso en espera (" + to_string(espera.size()) + ")", esLines, TL);

        vector<string> L;
        L.insert(L.end(), infoBox.begin(), infoBox.end());
        L.insert(L.end(), esBox.begin(), esBox.end());

        int msgInnerH = max(1, (int)L.size() - 2);
        vector<string> ms;
        {
            const deque<string>& bit = vista().bitacora;
            vector<string> candidatas;
            for (size_t i = 0; i < bit.size(); i++) {
                vector<string> env = envolver(bit[i], TR - 4);
                for (size_t j = 0; j < env.size(); j++) {
                    string t = recortar(env[j], TR - 4);
                    candidatas.push_back((i + 1 == bit.size()) ? (NEG + t + RST) : t);
                }
            }
            size_t desde = candidatas.size() > (size_t)msgInnerH ? candidatas.size() - (size_t)msgInnerH : 0;
            for (size_t i = desde; i < candidatas.size(); i++) ms.push_back(candidatas[i]);
        }
        vector<string> R = cajaV("Mensajes", ms, TR, msgInnerH);

        // memoria
        vector<string> ml = memoriaBloques(mem, r, buddy, WF, total);
        ml.push_back("");
        {
            string holgada = color(C_LIBRE, " ") + " libre   " + color(C_OCUPADO, " ") + " ocupado   " +
                            color(C_BUSCA, " ") + " revisando   " + color(C_MEJOR, " ") + " mejor/split   " +
                            color(C_ELEGIDO, " ") + " elegido";
            string compacta = color(C_LIBRE, " ") + " libre  " + color(C_OCUPADO, " ") + " ocupado  " +
                            color(C_BUSCA, " ") + " revisa  " + color(C_MEJOR, " ") + " mejor/split  " +
                            color(C_ELEGIDO, " ") + " elegido";
            ml.push_back(largoVisible(holgada) <= WF ? holgada : compacta);
        }
        vector<string> memBox = cajaV("Memoria (" + to_string(total) + " KB)", ml, Wtot);

        // fila de abajo
        const int RW2 = min(44, max(32, Wtot / 3));
        const int LW2 = Wtot - RW2 - 1;
        const int WL2 = LW2 - 4;

        vector<string> rl;
        string sig;
        if (cola.empty()) {
            rl.push_back(centrar("lista vacía", WL2));
        } else {
            vector<string> items;
            vector<int> lens;
            for (size_t k = 0; k < cola.size(); ++k) {
                string ch = color(k == 0 ? C_BUSCA : C_COLA,
                                " P" + to_string(cola[k].id) + " t=" + to_string(cola[k].tRes) + " ");
                items.push_back(ch);
                lens.push_back(largoVisible(ch));
            }
            vector<string> lineas; 
            size_t k = 0;
            while (k < items.size()) {
                size_t j = k;
                int len = 0;
                while (j < items.size() && (j == k || len + 1 + lens[j] <= WL2 - 4)) {
                    len += (j == k ? 0 : 1) + lens[j];
                    ++j;
                }
                string line;
                for (size_t q = j; q-- > k;) {
                    line += items[q];
                    if (q > k) line += " ";
                }
                if (k == 0) line += "  →";
                lineas.push_back(string(max(0, WL2 - largoVisible(line)), ' ') + line);
                k = j;
            }
            // de abajo hacia arriba
            reverse(lineas.begin(), lineas.end());
            rl = lineas;
            sig = "siguiente proceso: P" + to_string(cola[0].id);
        }
        while (rl.size() < 2) rl.insert(rl.begin(), "");   
        {
            string izq = "[ENTER] Salir";
            int hueco = max(1, WL2 - (int)izq.size() - (int)sig.size());
            rl.push_back(NEG + izq + RST + string(hueco, ' ') + NEG + sig + RST);
        }
        int innerBottom = max(3, (int)rl.size());
        vector<string> rrBox = cajaV("Lista RR (" + to_string(cola.size()) + ")", rl, LW2, innerBottom);

        vector<string> cs;
        if (vista().cpuActivo) {
            const Celda& c = vista().cpu;
            cs.push_back(centrar(color(C_ELEGIDO, "   P" + to_string(c.id) + "   "), RW2 - 4));
            cs.push_back(centrar("tiempo res: " + to_string(c.tRes), RW2 - 4));
            cs.push_back(centrar("tamaño: " + to_string(c.tamProc) + " KB", RW2 - 4));
        } else {
            cs.push_back("");
            cs.push_back(centrar("CPU libre", RW2 - 4));
        }
        vector<string> cpuBox = cajaV("CPU - proceso en ejecución", cs, RW2, innerBottom);

        // tabla de procesos
        const int GW = 36;
        const int G = max(2, (Wtot - 4) / GW);
        size_t mostrar = filas.size();
        int porGrupo = max(1, (int)((mostrar + G - 1) / G));
        auto fmt = [](const string& a, const string& b, const string& c, const string& d, const string& e) {
            return rellenar(a, 5) + rellenar(b, 9) + rellenar(c, 6) + rellenar(d, 6) + rellenar(e, 8);
        };
        vector<string> ts;
        {
            string hdr;
            for (int g = 0; g < G; g++) {
                if ((size_t)g * porGrupo < mostrar)
                    hdr += color(C_LIBRE, fmt("ID", "Tamaño", "T.ej", "T.res", "Estado")) + "  ";
                else
                    hdr += string(GW, ' ');
            }
            ts.push_back(hdr);
            for (int rr = 0; rr < porGrupo; rr++) {
                string row;
                for (int g = 0; g < G; g++) {
                    size_t idx = (size_t)g * porGrupo + rr;
                    if (idx < mostrar) {
                        const Fila& f = filas[idx];
                        row += fmt("P" + to_string(f.id), to_string(f.tam) + " KB", to_string(f.total),
                                to_string(f.rest), f.estado) + "  ";
                    } else {
                        row += string(GW, ' ');
                    }
                }
                ts.push_back(row);
            }
        }
        vector<string> tablaBox = cajaV("Procesos activos (" + to_string(filas.size()) + ")", ts, Wtot);

        ostringstream o;
        for (size_t i = 0; i < tituloBox.size(); i++) o << tituloBox[i] << "\033[K\n";
        unir(o, L, TL, R, TR);
        for (size_t i = 0; i < memBox.size(); i++) o << memBox[i] << "\033[K\n";
        unir(o, rrBox, LW2, cpuBox, RW2);
        for (size_t i = 0; i < tablaBox.size(); i++) o << tablaBox[i] << "\033[K\n";

        vector<string> lineas;
        {
            istringstream is(o.str());
            string ln;
            while (getline(is, ln)) lineas.push_back(ln);
        }
        lock_guard<mutex> lk(mtxPantalla());
        frameActual() = lineas;
        pintarVisor();
    }

    //portada y captura de datos
    static inline bool terminalChica() {
        int filas = 0, cols = 0;
        if (plat::tamano(filas, cols))
            return cols < COLS_MIN || filas < FILAS_MIN;
        return false;
    }

    static inline void portada() {
        limpiar();
        int inW = ANCHO - 4;
        string bloques = color(C_LIBRE, "   libre   ") + color(C_OCUPADO, "    P1    ") + color(C_OCUPADO, "    P2    ") +
                        color(C_LIBRE, "   libre   ") + color(C_OCUPADO, "    P3    ") +
                        color(C_BUSCA, "  cpu  ") + color(C_ELEGIDO, "  ok  ");

        vector<string> banner = {
        u8"╔════════════════════════════════════════════════════════════════════════╗",
        u8"║  ███████╗██╗███╗   ███╗██╗   ██╗██╗      █████╗ ██████╗  ██████╗ ██████╗  ║",
        u8"║  ██╔════╝██║████╗ ████║██║   ██║██║     ██╔══██╗██╔══██╗██╔═══██╗██╔══██╗ ║",
        u8"║  ███████╗██║██╔████╔██║██║   ██║██║     ███████║██║  ██║██║   ██║██████╔╝ ║",
        u8"║  ╚════██║██║██║╚██╔╝██║██║   ██║██║     ██╔══██║██║  ██║██║   ██║██╔══██╗ ║",
        u8"║  ███████║██║██║ ╚═╝ ██║╚██████╔╝███████╗██║  ██║██████╔╝╚██████╔╝██║  ██║ ║",
        u8"║  ╚══════╝╚═╝╚═╝     ╚═╝ ╚═════╝ ╚══════╝╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚═╝  ╚═╝ ║",
        u8"╚════════════════════════════════════════════════════════════════════════╝"
    };


        vector<string> ls;
        ls.push_back("");
        for (size_t i = 0; i < banner.size(); ++i) {
            ls.push_back(ROSA + NEG + centrar(banner[i], inW) + RST);
        }
        ls.push_back("");
        ls.push_back(centrar("Round Robin  +  Mejor Ajuste / Buddy System", inW));
        ls.push_back("");
        ls.push_back(centrar(bloques, inW));
        ls.push_back("");

        caja(cout, "INICIO", ls, ALTO_PANTALLA);
        for (int i = 0; i <= 30; i++) {
            cout << "\r  Cargando [" << ROSA << string(i, '#') << RST << string(30 - i, '.') << "]" << flush;
            this_thread::sleep_for(chrono::milliseconds(40));
        }
        cout << "\n\n  Presiona ENTER para comenzar...";
        string t;
        getline(cin, t);
    }

    static inline int leerInt(const string& prompt, int lo, int hi) {
        string l;
        while (true) {
            cout << prompt << flush;
            if (!getline(cin, l)) exit(0);
            try {
                size_t p = 0;
                long long v = stoll(l, &p);
                if (p == l.size() && v >= (long long)lo && v <= (long long)hi) return (int)v;
            } catch (...) {}
            cout << "  " << ROSA << "Valor no valido: escribe un entero entre " << lo << " y " << hi << "." << RST << "\n";
        }
    }

    static inline void pantallaConfig(const Config& c, int paso) {
        limpiar();
        string campos[6] = {"Tamaño de memoria", "Tamaño máximo de proceso", "Quantum máximo del proceso",
                            "Quantum del sistema", "Algoritmo de asignación", "Velocidad del simulador"};
        string val[6] = {to_string(c.memMB) + " MB", to_string(c.tamMax) + " KB", to_string(c.quantumMax),
                        to_string(c.quantum), c.bestFit ? "Mejor Ajuste" : "Buddy System",
                        to_string(c.velocidadMs) + " ms"};
        vector<string> ls;
        ls.push_back("");
        for (int i = 0; i < 6; i++) {
            string marca = i < paso ? "[x]" : (i == paso ? " > " : "[ ]");
            ls.push_back("  " + marca + " " + rellenar(campos[i], 30) + (i < paso ? NEG + val[i] + RST : ""));
        }
        caja(cout, "CONFIGURACIÓN", ls, ALTO_PANTALLA);
        cout << "\n";
    }

    static inline Config pedirConfig() {
        Config c;
        pantallaConfig(c, 0);
        cout << "  1) 1 MB    2) 4 MB    3) 8 MB\n";
        int opcionMem = leerInt("  Opcion de memoria: ", 1, 3);
        c.memMB = (opcionMem == 1 ? 1 : opcionMem == 2 ? 4 : 8);

        pantallaConfig(c, 1);
        c.tamMax = leerInt("  Tamaño máximo de proceso en KB (1-" + to_string(c.memMB * 1024) + "): ", 1, c.memMB * 1024);

        pantallaConfig(c, 2);
        c.quantumMax = leerInt("  Quantum máximo del proceso (sin limite superior, >= 1): ", 1, INT_MAX);

        pantallaConfig(c, 3);
        c.quantum = leerInt("  Quantum del sistema (1-" + to_string(c.quantumMax) + "): ", 1, c.quantumMax);

        pantallaConfig(c, 4);
        cout << "  1) Mejor Ajuste    2) Buddy System\n";
        c.bestFit = (leerInt("  Opcion: ", 1, 2) == 1);

        pantallaConfig(c, 5);
        c.velocidadMs = leerInt("  Velocidad del simulador en ms (100-10000): ", 100, 10000);

        // No permite iniciar la simulacion hasta que la terminal tenga el tamano minimo
        while (terminalChica()) {
            pantallaConfig(c, 6);
            struct winsize w {};
            int colsAct = 0, filasAct = 0;
            if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &w) == 0) {
                colsAct = w.ws_col;
                filasAct = w.ws_row;
            }
            cout << "  " << ROSA
                    << "No se puede iniciar aun: agranda la terminal a minimo "
                    << COLS_MIN << " columnas x " << FILAS_MIN << " filas"
                    << " (actual: " << colsAct << "x" << filasAct << ")."
                    << RST << "\n";
            cout << "  Presiona ENTER para reintentar una vez ajustada la ventana...";
            string reintento;
            if (!getline(cin, reintento)) exit(0);
        }

        pantallaConfig(c, 6);
        cout << "  ENTER para iniciar la simulacion...";
        string t;
        getline(cin, t);
        return c;
    }
};