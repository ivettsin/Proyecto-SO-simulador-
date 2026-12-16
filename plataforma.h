#pragma once
// Todo lo que depende del sistema operativo (Mac/Linux y Windows).

#include <string>
#include <vector>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <algorithm>
#include <iostream>
#include <streambuf>
#include <thread>
#include <chrono>
#include <cstddef>

#if defined(_MSC_VER) && defined(_MSVC_EXECUTION_CHARACTER_SET) && _MSVC_EXECUTION_CHARACTER_SET != 65001
#error "En Visual Studio compila con la opcion /utf-8 (el codigo tiene caracteres como Ó y │)."
#endif

#ifdef _WIN32

#ifndef NOMINMAX
#define NOMINMAX
#endif

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#include <windows.h>

#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif

#else

#include <sys/ioctl.h>
#include <unistd.h>
#include <termios.h>
#include <poll.h>

#endif

namespace plat {

    enum class Ev {
        Enter,
        Arriba,
        Abajo,
        PgArriba,
        PgAbajo,
        Inicio,
        Fin,
        RuedaArriba,
        RuedaAbajo
    };

    #ifdef _WIN32

        // WINDOWS

        inline void escribirBytes(const char* s, std::size_t n) {

            HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
            DWORD modo = 0;

            if (GetConsoleMode(h, &modo)) {

                int w = MultiByteToWideChar(
                    CP_UTF8, 0, s, (int)n, nullptr, 0
                );

                if (w <= 0)
                    return;

                std::wstring ws((std::size_t)w, L'\0');

                MultiByteToWideChar(
                    CP_UTF8, 0, s, (int)n, &ws[0], w
                );

                std::size_t off = 0;

                while (off < ws.size()) {

                    DWORD lote = (DWORD)std::min<std::size_t>(
                        ws.size() - off, 8192
                    );

                    DWORD escrito = 0;

                    if (!WriteConsoleW(
                        h, ws.data() + off, lote, &escrito, nullptr
                    ) || escrito == 0)
                        break;

                    off += escrito;
                }
            }
            else {

                // Salida redirigida a archivo o tubería.
                DWORD escrito = 0;

                WriteFile(h, s, (DWORD)n, &escrito, nullptr);
            }
        }

        // cout pasa por aquí en Windows.
        class BufConsola : public std::streambuf {

            std::string b;

            // Longitud de b sin cortar un carácter UTF-8 a la mitad.
            static std::size_t completo(const std::string& s) {

                std::size_t n = s.size();
                std::size_t j = n;
                std::size_t cont = 0;

                while (j > 0 && cont < 3 &&
                    ((unsigned char)s[j - 1] & 0xC0) == 0x80) {
                    j--;
                    cont++;
                }

                if (j > 0) {

                    unsigned char lead = (unsigned char)s[j - 1];

                    std::size_t need =
                        lead >= 0xF0 ? 4 :
                        lead >= 0xE0 ? 3 :
                        lead >= 0xC0 ? 2 : 1;

                    if (n - (j - 1) < need)
                        return j - 1;
                }

                return n;
            }

            void vaciar(bool todo) {

                std::size_t n = todo ? b.size() : completo(b);

                if (n)
                    escribirBytes(b.data(), n);

                b.erase(0, n);
            }

        protected:

            int_type overflow(int_type c) override {

                if (c != traits_type::eof()) {

                    b.push_back((char)c);

                    if (b.size() >= 65536)
                        vaciar(false);
                }

                return traits_type::not_eof(c);
            }

            std::streamsize xsputn(
                const char* s,
                std::streamsize n
            ) override {

                b.append(s, (std::size_t)n);

                if (b.size() >= 65536)
                    vaciar(false);

                return n;
            }

            int sync() override {
                vaciar(true);
                return 0;
            }
        };

        // Devuelve false si la consola no aceptó los códigos ANSI.
        inline bool inicializarConsola() {

            SetConsoleOutputCP(CP_UTF8);

            HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
            DWORD m = 0;

            bool ok = true;

            if (GetConsoleMode(h, &m))
                ok = SetConsoleMode(
                    h,
                    m | ENABLE_PROCESSED_OUTPUT |
                    ENABLE_VIRTUAL_TERMINAL_PROCESSING
                ) != 0;

            static BufConsola buf;
            std::cout.rdbuf(&buf);

            return ok;
        }

        inline bool tamano(int& filas, int& cols) {

            CONSOLE_SCREEN_BUFFER_INFO info;

            if (!GetConsoleScreenBufferInfo(
                GetStdHandle(STD_OUTPUT_HANDLE), &info
            ))
                return false;

            cols = info.srWindow.Right - info.srWindow.Left + 1;
            filas = info.srWindow.Bottom - info.srWindow.Top + 1;

            return cols > 0 && filas > 0;
        }

        inline void escribir(const char* s) {
            escribirBytes(s, std::strlen(s));
        }

        inline DWORD& modoEntradaOrig() {
            static DWORD m = 0;
            return m;
        }

        inline bool& entradaCrudaActiva() {
            static bool b = false;
            return b;
        }

        inline void entradaCruda() {

            HANDLE h = GetStdHandle(STD_INPUT_HANDLE);

            if (!entradaCrudaActiva())
                GetConsoleMode(h, &modoEntradaOrig());

            SetConsoleMode(
                h,
                ENABLE_EXTENDED_FLAGS |
                ENABLE_MOUSE_INPUT |
                ENABLE_PROCESSED_INPUT
            );

            entradaCrudaActiva() = true;
        }

        inline void entradaNormal(const char* secuenciaFinal = "") {

            escribir(secuenciaFinal);

            if (!entradaCrudaActiva())
                return;

            HANDLE h = GetStdHandle(STD_INPUT_HANDLE);

            DWORD t0 = GetTickCount();

            FlushConsoleInputBuffer(h);

            while (
                WaitForSingleObject(h, 300) == WAIT_OBJECT_0 &&
                GetTickCount() - t0 < 2000
            ) {
                FlushConsoleInputBuffer(h);
            }

            SetConsoleMode(h, modoEntradaOrig());

            entradaCrudaActiva() = false;
        }

        // Espera hasta timeoutMs y agrega los eventos recibidos.
        // false = la entrada se cerró.
        inline bool leerEventos(
            std::vector<Ev>& out,
            int timeoutMs
        ) {

            HANDLE h = GetStdHandle(STD_INPUT_HANDLE);

            DWORD r = WaitForSingleObject(h, (DWORD)timeoutMs);

            if (r == WAIT_TIMEOUT)
                return true;

            if (r != WAIT_OBJECT_0)
                return false;

            DWORD n = 0;

            if (!GetNumberOfConsoleInputEvents(h, &n))
                return false;

            if (n == 0)
                return true;

            std::vector<INPUT_RECORD> recs(
                std::min<DWORD>(n, 512)
            );

            DWORD leidos = 0;

            if (!ReadConsoleInputW(
                h, recs.data(), (DWORD)recs.size(), &leidos
            ))
                return false;

            for (DWORD i = 0; i < leidos; ++i) {

                const INPUT_RECORD& rec = recs[i];

                if (rec.EventType == KEY_EVENT) {

                    const KEY_EVENT_RECORD& k = rec.Event.KeyEvent;

                    if (!k.bKeyDown)
                        continue;

                    int veces = std::max<int>(1, k.wRepeatCount);
                    wchar_t ch = k.uChar.UnicodeChar;

                    for (int q = 0; q < veces; ++q) {

                        if (k.wVirtualKeyCode == VK_RETURN ||
                            ch == L'q' || ch == L'Q')
                            out.push_back(Ev::Enter);

                        else if (k.wVirtualKeyCode == VK_UP || ch == L'k')
                            out.push_back(Ev::Arriba);

                        else if (k.wVirtualKeyCode == VK_DOWN || ch == L'j')
                            out.push_back(Ev::Abajo);

                        else if (k.wVirtualKeyCode == VK_PRIOR)
                            out.push_back(Ev::PgArriba);

                        else if (k.wVirtualKeyCode == VK_NEXT)
                            out.push_back(Ev::PgAbajo);

                        else if (k.wVirtualKeyCode == VK_HOME)
                            out.push_back(Ev::Inicio);

                        else if (k.wVirtualKeyCode == VK_END)
                            out.push_back(Ev::Fin);
                    }
                }

                else if (rec.EventType == MOUSE_EVENT) {

                    const MOUSE_EVENT_RECORD& m = rec.Event.MouseEvent;

                    if (m.dwEventFlags & MOUSE_WHEELED) {

                        short d = (short)HIWORD(m.dwButtonState);

                        out.push_back(
                            d > 0 ? Ev::RuedaArriba : Ev::RuedaAbajo
                        );
                    }
                }
            }

            return true;
        }

    #else

        // MAC / LINUX

        inline bool inicializarConsola() {
            return true;
        }

        inline bool tamano(int& filas, int& cols) {

            struct winsize w;

            if (
                ioctl(STDOUT_FILENO, TIOCGWINSZ, &w) == 0 &&
                w.ws_row > 0 && w.ws_col > 0
            ) {
                filas = w.ws_row;
                cols = w.ws_col;
                return true;
            }

            return false;
        }

        // write()
        inline void escribir(const char* s) {

            std::size_t n = std::strlen(s);

            while (n > 0) {

                ssize_t r = ::write(STDOUT_FILENO, s, n);

                if (r <= 0)
                    break;

                s += r;
                n -= (std::size_t)r;
            }
        }

        inline struct termios& termiosOrig() {
            static struct termios t;
            return t;
        }

        inline bool& entradaCrudaActiva() {
            static bool b = false;
            return b;
        }

        inline void entradaCruda() {

            if (!entradaCrudaActiva())
                tcgetattr(STDIN_FILENO, &termiosOrig());

            struct termios t = termiosOrig();

            t.c_lflag &= ~(ICANON | ECHO);
            t.c_cc[VMIN] = 1;
            t.c_cc[VTIME] = 0;

            tcsetattr(STDIN_FILENO, TCSANOW, &t);

            entradaCrudaActiva() = true;

            escribir("\033[?1000h\033[?1006h\033[?1007l");
        }

        inline void entradaNormal(const char* secuenciaFinal = "") {

            if (!entradaCrudaActiva()) {
                escribir(secuenciaFinal);
                return;
            }

            escribir("\033[?1006l\033[?1000l");
            escribir(secuenciaFinal);

            using reloj = std::chrono::steady_clock;

            auto inicio = reloj::now();
            auto ultimo = inicio;

            while (true) {

                struct pollfd pf;

                pf.fd = STDIN_FILENO;
                pf.events = POLLIN;
                pf.revents = 0;

                int pr = poll(&pf, 1, 50);

                auto ahora = reloj::now();

                if (pr > 0) {

                    char tmp[4096];

                    if (read(STDIN_FILENO, tmp, sizeof tmp) <= 0)
                        break;

                    ultimo = ahora;
                }

                if (ahora - ultimo > std::chrono::milliseconds(300))
                    break;

                if (ahora - inicio > std::chrono::milliseconds(2000))
                    break;
            }

            tcsetattr(STDIN_FILENO, TCSAFLUSH, &termiosOrig());

            entradaCrudaActiva() = false;
        }

        // Espera hasta timeoutMs y agrega los eventos recibidos.
        // false = la entrada se cerró.
        // Lee en lotes y traduce las secuencias ESC.
        inline bool leerEventos(
            std::vector<Ev>& out,
            int timeoutMs
        ) {

            static std::string buf;

            struct pollfd pf;

            pf.fd = STDIN_FILENO;
            pf.events = POLLIN;
            pf.revents = 0;

            int pr = poll(&pf, 1, buf.empty() ? timeoutMs : 50);

            if (pr < 0)
                return true;

            if (pr == 0) {
                buf.clear();
                return true;
            }

            char tmp[4096];

            ssize_t n = read(STDIN_FILENO, tmp, sizeof tmp);

            if (n <= 0)
                return false;

            buf.append(tmp, (std::size_t)n);

            std::size_t i = 0;

            while (i < buf.size()) {

                unsigned char c = (unsigned char)buf[i];

                if (
                    c == '\n' || c == '\r' ||
                    c == 'q' || c == 'Q'
                ) {
                    out.push_back(Ev::Enter);
                    i++;
                    continue;
                }

                if (c == 'k') {
                    out.push_back(Ev::Arriba);
                    i++;
                    continue;
                }

                if (c == 'j') {
                    out.push_back(Ev::Abajo);
                    i++;
                    continue;
                }

                if (c != 27) {
                    i++;
                    continue;
                }

                if (i + 1 >= buf.size())
                    break;

                char c2 = buf[i + 1];

                if (c2 != '[' && c2 != 'O') {
                    i++;
                    continue;
                }

                std::size_t j = i + 2;

                while (
                    j < buf.size() &&
                    !(
                        (unsigned char)buf[j] >= 0x40 &&
                        (unsigned char)buf[j] <= 0x7E
                    )
                ) {
                    j++;
                }

                if (j >= buf.size())
                    break;

                std::string seq = buf.substr(i + 2, j - (i + 2));

                char fin = buf[j];

                i = j + 1;

                if (!seq.empty() && seq[0] == '<') {

                    int b = std::atoi(seq.c_str() + 1);

                    if (fin == 'M' && (b & 64))
                        out.push_back(
                            (b & 1) ? Ev::RuedaAbajo : Ev::RuedaArriba
                        );
                }

                else if (fin == 'A')
                    out.push_back(Ev::Arriba);

                else if (fin == 'B')
                    out.push_back(Ev::Abajo);

                else if (fin == 'H')
                    out.push_back(Ev::Inicio);

                else if (fin == 'F')
                    out.push_back(Ev::Fin);

                else if (fin == '~') {

                    int k = std::atoi(seq.c_str());

                    if (k == 5)
                        out.push_back(Ev::PgArriba);

                    else if (k == 6)
                        out.push_back(Ev::PgAbajo);

                    else if (k == 1 || k == 7)
                        out.push_back(Ev::Inicio);

                    else if (k == 4 || k == 8)
                        out.push_back(Ev::Fin);
                }
            }

            buf.erase(0, i);

            return true;
        }

    #endif

} // namespace plat