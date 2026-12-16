// ============================================================================
//  EL ÚLTIMO EXPERIMENTO  -  Proyecto Final de Programación I
//
//  Un científico debe escapar de su laboratorio:
//    FASE 1: resolver un acertijo de código para abrir la puerta.
//    FASE 2: laberinto tipo Pac-Man (versión con imágenes/sprites). Recoge 3 llaves, esquiva a los guardias
//            y llega a la salida antes de que se acabe el tiempo.
//
//  FINALES:  1) Acertijo fallado   2) Se acaba el tiempo
//            3) Sin vidas (guardias) 4) ¡Escape exitoso!  (único final bueno)
//
//  IMÁGENES: se cargan desde la carpeta "imagenes" (junto al .exe):
//     cientifico.png, guardia1..4.png, llave.png, puerta_cerrada.png, puerta_abierta.png
//  Si la carpeta no existe, el juego usa figuras dibujadas y funciona igual.
//
//  Requisitos de la rúbrica:
//    - P.O.O.     : clases Cientifico, Guardia, Acertijo, Laberinto, Juego
//    - Matrices   : mapa del laberinto + matriz de distancias (BFS)
//    - Algoritmos : recursivo (DFS, valida el mapa) e iterativo (BFS, persecución)
//    - Interfaz gráfica con SFML 3.x
// ============================================================================
#include <SFML/Graphics.hpp>
#include <optional>
#include <cstdint>
#include <vector>
#include <queue>
#include <string>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <iostream>
using namespace std;

// ----------------------------------------------------------------------------
//  CONSTANTES  (todo lo que se puede ajustar rápido está aquí arriba)
// ----------------------------------------------------------------------------
const int   FILAS              = 12;
const int   COLUMNAS           = 25;
const int   TAM                = 30;      // tamaño de cada celda en píxeles
const int   MARGEN_X           = 10;
const int   MARGEN_Y           = 90;
const int   ANCHO_VENTANA      = COLUMNAS * TAM + 2 * MARGEN_X;   // 770
const int   ALTO_VENTANA       = MARGEN_Y + FILAS * TAM + 50;     // 500

const int   INICIO_X           = 1;       // posición inicial del científico
const int   INICIO_Y           = 1;
const int   VIDAS_INICIALES    = 3;
const float TIEMPO_LIMITE      = 60.0f;   // segundos para escapar
const int   LLAVES_NECESARIAS  = 3;
const int   PUNTOS_PUNTO       = 10;
const int   PUNTOS_LLAVE       = 50;
const int   BONO_POR_SEGUNDO   = 5;       // bono al ganar por cada segundo sobrante

const float VEL_CIENTIFICO     = 0.12f;   // segundos entre pasos del científico
const float VEL_GUARDIA        = 0.30f;   // segundos entre pasos de un guardia
const int   RADIO_DETECCION    = 9;       // a cuántas celdas "ve" un guardia
const float TIEMPO_INVULNERABLE = 2.0f;   // protección tras ser atrapado

// ----------------------------------------------------------------------------
//  MAPA:  '#' pared   '.' punto   ' ' vacío   'K' llave   'E' salida
// ----------------------------------------------------------------------------
const char* PLANO[FILAS] = {
    "#########################",
    "# ....#.....#.....#....E#",
    "#.###.#.###.#.###.#.###.#",
    "#.#.....#....K#.....#...#",
    "#.#.#####.#####.#####.#.#",
    "#...#...............#...#",
    "###.#.#####.#.#####.#.###",
    "#.....#...#.#.#...#.....#",
    "#.#####.#.#.#.#.#.#####.#",
    "#.#K....#.......#.....#K#",
    "#...###...#####...###...#",
    "#########################"
};

// ============================================================================
//  CLASE LABERINTO: guarda la matriz del mapa y los algoritmos sobre ella
// ============================================================================
class Laberinto {
private:
    char celda[FILAS][COLUMNAS];

    // ALGORITMO RECURSIVO (DFS): recorre todas las celdas alcanzables desde
    // (x,y). Devuelve cuántas llaves encontró y marca si halló la salida.
    int explorar(int x, int y, bool visitado[FILAS][COLUMNAS], bool& salidaHallada) const {
        if (!dentro(x, y) || visitado[y][x] || celda[y][x] == '#') return 0;
        visitado[y][x] = true;

        int llaves = 0;
        if (celda[y][x] == 'K') llaves = 1;
        if (celda[y][x] == 'E') salidaHallada = true;

        // llamadas recursivas en las 4 direcciones
        llaves += explorar(x + 1, y, visitado, salidaHallada);
        llaves += explorar(x - 1, y, visitado, salidaHallada);
        llaves += explorar(x, y + 1, visitado, salidaHallada);
        llaves += explorar(x, y - 1, visitado, salidaHallada);
        return llaves;
    }

public:
    // Copia el plano de texto a la matriz de caracteres.
    void cargar() {
        for (int y = 0; y < FILAS; y++)
            for (int x = 0; x < COLUMNAS; x++)
                celda[y][x] = PLANO[y][x];
    }

    bool dentro(int x, int y) const {
        return x >= 0 && x < COLUMNAS && y >= 0 && y < FILAS;
    }
    char obtener(int x, int y) const { return celda[y][x]; }
    void poner(int x, int y, char c) { celda[y][x] = c; }
    bool esPared(int x, int y) const { return !dentro(x, y) || celda[y][x] == '#'; }

    // Validación del mapa: desde el inicio debe poder llegarse a la salida
    // y a todas las llaves necesarias.
    bool mapaValido() const {
        bool visitado[FILAS][COLUMNAS] = {};
        bool salida = false;
        int llaves = explorar(INICIO_X, INICIO_Y, visitado, salida);
        return salida && llaves >= LLAVES_NECESARIAS;
    }

    // ALGORITMO ITERATIVO (BFS): llena la matriz "dist" con la distancia en
    // pasos desde (ox,oy) hasta cada celda. Las paredes quedan en -1.
    void calcularDistancias(int ox, int oy, int dist[FILAS][COLUMNAS]) const {
        for (int y = 0; y < FILAS; y++)
            for (int x = 0; x < COLUMNAS; x++)
                dist[y][x] = -1;

        const int dx[4] = {0, 0, -1, 1};
        const int dy[4] = {-1, 1, 0, 0};

        queue<pair<int,int>> cola;
        dist[oy][ox] = 0;
        cola.push({ox, oy});

        while (!cola.empty()) {
            pair<int,int> actual = cola.front();
            cola.pop();
            for (int i = 0; i < 4; i++) {
                int nx = actual.first + dx[i];
                int ny = actual.second + dy[i];
                if (!esPared(nx, ny) && dist[ny][nx] == -1) {
                    dist[ny][nx] = dist[actual.second][actual.first] + 1;
                    cola.push({nx, ny});
                }
            }
        }
    }
};

// ============================================================================
//  CLASE CIENTIFICO (el jugador)
// ============================================================================
class Cientifico {
private:
    int x, y;
    int vidas;
    int puntos;
    int llaves;

public:
    Cientifico() { reiniciar(); }

    void reiniciar() {
        x = INICIO_X;
        y = INICIO_Y;
        vidas = VIDAS_INICIALES;
        puntos = 0;
        llaves = 0;
    }

    int obtenerX() const      { return x; }
    int obtenerY() const      { return y; }
    int obtenerVidas() const  { return vidas; }
    int obtenerPuntos() const { return puntos; }
    int obtenerLlaves() const { return llaves; }

    void mover(int nuevaX, int nuevaY) { x = nuevaX; y = nuevaY; }
    void sumarPuntos(int p)  { puntos += p; }
    void sumarLlave()        { llaves++; }

    // Al ser atrapado pierde una vida y vuelve al inicio.
    void perderVida() {
        vidas--;
        x = INICIO_X;
        y = INICIO_Y;
    }
};

// ============================================================================
//  CLASE GUARDIA (enemigo)
//  perseguidor = true  -> si ve al científico lo persigue con BFS
//  perseguidor = false -> solo patrulla al azar
// ============================================================================
class Guardia {
private:
    int x, y;
    int inicioX, inicioY;
    bool perseguidor;

public:
    Guardia(int posX, int posY, bool persigue) {
        x = inicioX = posX;
        y = inicioY = posY;
        perseguidor = persigue;
    }

    int obtenerX() const { return x; }
    int obtenerY() const { return y; }
    bool esPerseguidor() const { return perseguidor; }

    void moverA(int nuevaX, int nuevaY) { x = nuevaX; y = nuevaY; }
    void volverAlInicio() { x = inicioX; y = inicioY; }
};

// ============================================================================
//  CLASE ACERTIJO: genera un problema de código distinto en cada partida
//     int total = 0;
//     for (int i = 0; i < N; i++) { total += i * K; }
// ============================================================================
class Acertijo {
private:
    int n, k, respuesta;

public:
    Acertijo() : n(4), k(1), respuesta(6) {}

    void generar() {
        n = 4 + rand() % 3;      // N entre 4 y 6
        k = 1 + rand() % 3;      // K entre 1 y 3
        respuesta = 0;
        for (int i = 0; i < n; i++)      // la respuesta se calcula con el mismo ciclo
            respuesta += i * k;
    }

    string lineaCiclo() const {
        return "for (int i = 0; i < " + to_string(n) + "; i++) { total += i * " + to_string(k) + "; }";
    }
    bool esCorrecta(int valor) const { return valor == respuesta; }
};

// ============================================================================
//  CLASE JUEGO: controla estados, entrada, lógica y dibujo
// ============================================================================
enum Estado { MENU, ACERTIJO, JUEGO, FINAL };
enum TipoFinal { F_ACERTIJO, F_TIEMPO, F_ATRAPADO, F_ESCAPE };

class Juego {
private:
    sf::RenderWindow ventana;
    sf::Font fuente;

    Laberinto laberinto;
    Cientifico cientifico;
    vector<Guardia> guardias;
    Acertijo acertijo;

    Estado estado;
    TipoFinal tipoFinal;
    string respuestaTexto;       // lo que escribe el jugador en el acertijo
    float tiempoRestante;
    float invulnerable;          // segundos de protección restantes
    float acumCientifico;        // temporizadores de movimiento
    float acumGuardias;
    int pendDx, pendDy;          // última dirección presionada (para no perder toques cortos)
    string mensaje;
    float tiempoMensaje;
    int bonoFinal;

    // --- Solo para lo visual (no afectan la lógica) ---
    float tAnim;                     // reloj de animación
    sf::Vector2f visJugador;         // posición dibujada (en celdas); se suaviza hacia la real
    vector<sf::Vector2f> visGuardias;
    int mirarX, mirarY;              // hacia dónde mira el científico
    float destelloCaptura;           // destello rojo al ser atrapado
    sf::VertexArray paredes;         // paredes neón (se construyen una sola vez)

    // --- Imágenes (sprites) ---
    bool hayImagenes;                // true si se cargaron todos los PNG
    bool miraIzquierda;              // para voltear el sprite del científico
    sf::Texture texCientifico, texLlave, texPuertaCerrada, texPuertaAbierta;
    sf::Texture texGuardia[4];

    // ------------------------------------------------------------------
    //  Preparación de partida
    // ------------------------------------------------------------------
    void crearGuardias() {
        guardias.clear();
        guardias.push_back(Guardia(7, 5, true));
        guardias.push_back(Guardia(15, 3, true));
        guardias.push_back(Guardia(11, 7, true));
        guardias.push_back(Guardia(21, 9, false));   // este solo patrulla
    }

    void nuevaPartida() {
        laberinto.cargar();
        cientifico.reiniciar();
        crearGuardias();
        acertijo.generar();
        respuestaTexto = "";
        tiempoRestante = TIEMPO_LIMITE;
        invulnerable = 0;
        acumCientifico = acumGuardias = 0;
        pendDx = pendDy = 0;
        mensaje = "";
        tiempoMensaje = 0;
        bonoFinal = 0;
        mirarX = 1; mirarY = 0;
        miraIzquierda = false;
        destelloCaptura = 0;
        sincronizarVisual();
        estado = ACERTIJO;
    }

    void terminar(TipoFinal f) {
        tipoFinal = f;
        estado = FINAL;
    }

    void mostrarMensaje(const string& texto, float segundos) {
        mensaje = texto;
        tiempoMensaje = segundos;
    }

    // ------------------------------------------------------------------
    //  Lógica del laberinto
    // ------------------------------------------------------------------
    bool hayGuardiaEn(int x, int y) const {
        for (const Guardia& g : guardias)
            if (g.obtenerX() == x && g.obtenerY() == y) return true;
        return false;
    }

    // Un guardia puede entrar a una celda si no es pared, no es la salida
    // y no está ocupada por otro guardia.
    bool guardiaPuedeEntrar(int x, int y) const {
        if (laberinto.esPared(x, y)) return false;
        if (laberinto.obtener(x, y) == 'E') return false;
        return !hayGuardiaEn(x, y);
    }

    void capturar() {
        cientifico.perderVida();
        if (cientifico.obtenerVidas() <= 0) {
            terminar(F_ATRAPADO);
            return;
        }
        for (Guardia& g : guardias) g.volverAlInicio();
        invulnerable = TIEMPO_INVULNERABLE;
        destelloCaptura = 0.6f;
        sincronizarVisual();
        mostrarMensaje("¡Un guardia te atrapó! Te quedan " +
                       to_string(cientifico.obtenerVidas()) + " vidas.", 2.5f);
    }

    void moverCientifico(int dx, int dy) {
        int nx = cientifico.obtenerX() + dx;
        int ny = cientifico.obtenerY() + dy;
        if (laberinto.esPared(nx, ny)) return;

        char c = laberinto.obtener(nx, ny);

        // Regla: la salida está bloqueada hasta tener todas las llaves.
        if (c == 'E' && cientifico.obtenerLlaves() < LLAVES_NECESARIAS) {
            int faltan = LLAVES_NECESARIAS - cientifico.obtenerLlaves();
            mostrarMensaje("Puerta bloqueada: te faltan " + to_string(faltan) + " llaves.", 2.0f);
            return;
        }

        cientifico.mover(nx, ny);
        mirarX = dx;
        mirarY = dy;
        if (dx != 0) miraIzquierda = (dx < 0);

        if (c == '.') {
            laberinto.poner(nx, ny, ' ');
            cientifico.sumarPuntos(PUNTOS_PUNTO);
        } else if (c == 'K') {
            laberinto.poner(nx, ny, ' ');
            cientifico.sumarLlave();
            cientifico.sumarPuntos(PUNTOS_LLAVE);
            mostrarMensaje("¡Llave obtenida! (" + to_string(cientifico.obtenerLlaves()) +
                           "/" + to_string(LLAVES_NECESARIAS) + ")", 1.5f);
        } else if (c == 'E') {
            bonoFinal = (int)tiempoRestante * BONO_POR_SEGUNDO;
            cientifico.sumarPuntos(bonoFinal);
            terminar(F_ESCAPE);
            return;
        }

        if (invulnerable <= 0 && hayGuardiaEn(nx, ny)) capturar();
    }

    // Los guardias usan la matriz de distancias (BFS) calculada desde el
    // científico: si lo "ven" dan el paso al vecino con MENOR distancia.
    // Si no lo ven (o son patrulleros) se mueven al azar.
    void moverGuardias() {
        int dist[FILAS][COLUMNAS];
        laberinto.calcularDistancias(cientifico.obtenerX(), cientifico.obtenerY(), dist);

        const int dx[4] = {0, 0, -1, 1};
        const int dy[4] = {-1, 1, 0, 0};

        for (Guardia& g : guardias) {
            int mejorDir = -1;
            int distActual = dist[g.obtenerY()][g.obtenerX()];

            if (g.esPerseguidor() && distActual != -1 && distActual <= RADIO_DETECCION) {
                int mejorDist = distActual;
                for (int i = 0; i < 4; i++) {
                    int nx = g.obtenerX() + dx[i];
                    int ny = g.obtenerY() + dy[i];
                    if (guardiaPuedeEntrar(nx, ny) && dist[ny][nx] != -1 && dist[ny][nx] < mejorDist) {
                        mejorDist = dist[ny][nx];
                        mejorDir = i;
                    }
                }
            } else {
                for (int intento = 0; intento < 10; intento++) {
                    int i = rand() % 4;
                    if (guardiaPuedeEntrar(g.obtenerX() + dx[i], g.obtenerY() + dy[i])) {
                        mejorDir = i;
                        break;
                    }
                }
            }

            if (mejorDir != -1)
                g.moverA(g.obtenerX() + dx[mejorDir], g.obtenerY() + dy[mejorDir]);

            if (invulnerable <= 0 &&
                g.obtenerX() == cientifico.obtenerX() && g.obtenerY() == cientifico.obtenerY()) {
                capturar();
                return;   // los guardias volvieron al inicio, se corta el turno
            }
        }
    }

    // ------------------------------------------------------------------
    //  Actualización por cuadro (dt = segundos desde el cuadro anterior)
    // ------------------------------------------------------------------
    void actualizar(float dt) {
        if (estado != JUEGO) return;

        tiempoRestante -= dt;
        if (tiempoRestante <= 0) { terminar(F_TIEMPO); return; }

        if (invulnerable > 0) invulnerable -= dt;
        if (tiempoMensaje > 0) tiempoMensaje -= dt;

        // Movimiento del científico leyendo el teclado (permite mantener la tecla)
        acumCientifico += dt;
        if (acumCientifico >= VEL_CIENTIFICO && ventana.hasFocus()) {
            int dx = 0, dy = 0;
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up))         dy = -1;
            else if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down))  dy = 1;
            else if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left))  dx = -1;
            else if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right)) dx = 1;

            if (dx == 0 && dy == 0) { dx = pendDx; dy = pendDy; }   // toque corto

            if (dx != 0 || dy != 0) {
                pendDx = pendDy = 0;
                moverCientifico(dx, dy);
                acumCientifico = 0;
            }
        }
        if (estado != JUEGO) return;

        // Movimiento de los guardias
        acumGuardias += dt;
        if (acumGuardias >= VEL_GUARDIA) {
            moverGuardias();
            acumGuardias = 0;
        }
    }

    // ------------------------------------------------------------------
    //  Entrada de eventos
    // ------------------------------------------------------------------
    void procesarEventos() {
        // En SFML 3 pollEvent() devuelve un optional<Event>
        while (const optional<sf::Event> e = ventana.pollEvent()) {
            if (e->is<sf::Event::Closed>()) ventana.close();

            if (const auto* tecla = e->getIf<sf::Event::KeyPressed>()) {
                if (tecla->code == sf::Keyboard::Key::Escape)
                    ventana.close();
                else if (estado == MENU && tecla->code == sf::Keyboard::Key::Enter)
                    nuevaPartida();
                else if (estado == FINAL && tecla->code == sf::Keyboard::Key::R)
                    nuevaPartida();
                else if (estado == JUEGO)
                    registrarDireccion(tecla->code);
            }
            else if (estado == ACERTIJO) {
                if (const auto* texto = e->getIf<sf::Event::TextEntered>())
                    procesarTextoAcertijo(texto->unicode);
            }
        }
    }

    void registrarDireccion(sf::Keyboard::Key tecla) {
        if (tecla == sf::Keyboard::Key::W || tecla == sf::Keyboard::Key::Up)         { pendDx = 0;  pendDy = -1; }
        else if (tecla == sf::Keyboard::Key::S || tecla == sf::Keyboard::Key::Down) { pendDx = 0;  pendDy = 1; }
        else if (tecla == sf::Keyboard::Key::A || tecla == sf::Keyboard::Key::Left) { pendDx = -1; pendDy = 0; }
        else if (tecla == sf::Keyboard::Key::D || tecla == sf::Keyboard::Key::Right){ pendDx = 1;  pendDy = 0; }
    }

    void procesarTextoAcertijo(std::uint32_t c) {
        if (c >= '0' && c <= '9') {
            if (respuestaTexto.size() < 4) respuestaTexto += (char)c;
        } else if (c == 8) {                          // retroceso
            if (!respuestaTexto.empty()) respuestaTexto.pop_back();
        } else if (c == 13 || c == 10) {              // enter
            if (respuestaTexto.empty()) return;
            if (acertijo.esCorrecta(stoi(respuestaTexto))) {
                estado = JUEGO;
                mostrarMensaje("Acceso concedido. Recoge las 3 llaves y escapa.", 3.0f);
            } else {
                terminar(F_ACERTIJO);
            }
        }
    }

    // ------------------------------------------------------------------
    //  Efectos visuales (no afectan la lógica del juego)
    // ------------------------------------------------------------------
    // Copia las posiciones reales a las "dibujadas" (sin deslizamiento).
    void sincronizarVisual() {
        visJugador = sf::Vector2f((float)cientifico.obtenerX(), (float)cientifico.obtenerY());
        visGuardias.clear();
        for (const Guardia& g : guardias)
            visGuardias.push_back(sf::Vector2f((float)g.obtenerX(), (float)g.obtenerY()));
    }

    // Cada cuadro, lo dibujado se acerca a la posición real: movimiento suave.
    void animarVisual(float dt) {
        float kJ = min(1.0f, dt * 20.0f);
        float kG = min(1.0f, dt * 12.0f);
        sf::Vector2f objetivo((float)cientifico.obtenerX(), (float)cientifico.obtenerY());
        visJugador += (objetivo - visJugador) * kJ;
        for (size_t i = 0; i < guardias.size() && i < visGuardias.size(); i++) {
            sf::Vector2f o((float)guardias[i].obtenerX(), (float)guardias[i].obtenerY());
            visGuardias[i] += (o - visGuardias[i]) * kG;
        }
    }

    // Centro de la celda (cx,cy) en píxeles.
    sf::Vector2f aPantalla(float cx, float cy) const {
        return sf::Vector2f(MARGEN_X + cx * TAM + TAM / 2.0f, MARGEN_Y + cy * TAM + TAM / 2.0f);
    }

    // ---- imágenes ----
    bool cargarTextura(sf::Texture& tex, const string& archivo) {
        streambuf* original = sf::err().rdbuf(nullptr);          // oculta avisos si no existe
        // streambuf* original = sf::err().rdbuf(nullptr);
        bool ok = tex.loadFromFile("imagenes/" + archivo);
        // sf::err().rdbuf(original);
        sf::err().rdbuf(original);
        if (!ok) {
        cerr << "Fallo al cargar: imagenes/" << archivo << endl;
        }
        if (ok) {
            tex.setSmooth(true);
            if (!tex.generateMipmap()) { /* si falla, igual se ve bien */ }   // más suave al reducir
        }
        return ok;
    }

    void cargarImagenes() {
        bool ok = cargarTextura(texCientifico, "cientifico.png");
        ok = cargarTextura(texLlave, "llave.png") && ok;
        ok = cargarTextura(texPuertaCerrada, "puerta_cerrada.png") && ok;
        ok = cargarTextura(texPuertaAbierta, "puerta_abierta.png") && ok;
        for (int i = 0; i < 4; i++)
            ok = cargarTextura(texGuardia[i], "guardia" + to_string(i + 1) + ".png") && ok;

        hayImagenes = ok;
        if (!ok)
            cerr << "Aviso: no se encontro la carpeta 'imagenes'. Se usan figuras dibujadas." << endl;
    }

    // Dibuja una imagen centrada en (x,y) con "lado" píxeles de ancho.
    void dibujarSprite(const sf::Texture& tex, float x, float y, float lado, bool voltear = false) {
        sf::Sprite sp(tex);
        sf::Vector2u t = tex.getSize();
        float esc = lado / t.x;
        sp.setOrigin({t.x / 2.0f, t.y / 2.0f});
        sp.setScale({voltear ? -esc : esc, esc});
        sp.setPosition({x, y});
        ventana.draw(sp);
    }

    // ---- figuras básicas ----
    void rect(float x, float y, float w, float h, sf::Color c) {
        sf::RectangleShape r(sf::Vector2f(w, h));
        r.setPosition({x, y});
        r.setFillColor(c);
        ventana.draw(r);
    }

    void circulo(float x, float y, float r, sf::Color c) {
        sf::CircleShape s(r);
        s.setOrigin({r, r});
        s.setPosition({x, y});
        s.setFillColor(c);
        ventana.draw(s);
    }

    // Halo de luz: círculos concéntricos cada vez más transparentes.
    void brillo(float x, float y, float r, sf::Color c) {
        for (int i = 3; i >= 1; i--) {
            int div = (i == 1) ? 3 : (i == 2 ? 4 : 6);
            circulo(x, y, r + i * 4.0f, sf::Color(c.r, c.g, c.b, (std::uint8_t)(c.a / div)));
        }
    }

    // Recuadro con borde de 2 px.
    void panel(float x, float y, float w, float h, sf::Color fondo, sf::Color borde) {
        rect(x, y, w, h, fondo);
        rect(x, y, w, 2, borde);
        rect(x, y + h - 2, w, 2, borde);
        rect(x, y, 2, h, borde);
        rect(x + w - 2, y, 2, h, borde);
    }

    // Fondo con degradado vertical.
    void degradado(sf::Color arriba, sf::Color abajo) {
        sf::Vertex v[4];
        v[0].position = sf::Vector2f(0, 0);                              v[0].color = arriba;
        v[1].position = sf::Vector2f((float)ANCHO_VENTANA, 0);           v[1].color = arriba;
        v[2].position = sf::Vector2f(0, (float)ALTO_VENTANA);            v[2].color = abajo;
        v[3].position = sf::Vector2f((float)ANCHO_VENTANA, (float)ALTO_VENTANA); v[3].color = abajo;
        ventana.draw(v, 4, sf::PrimitiveType::TriangleStrip);
    }

    void corazon(float x, float y, float t, sf::Color c) {
        circulo(x - t * 0.5f, y - t * 0.2f, t * 0.55f, c);
        circulo(x + t * 0.5f, y - t * 0.2f, t * 0.55f, c);
        sf::ConvexShape punta;
        punta.setPointCount(3);
        punta.setPoint(0, sf::Vector2f(x - t * 1.0f, y - t * 0.05f));
        punta.setPoint(1, sf::Vector2f(x + t * 1.0f, y - t * 0.05f));
        punta.setPoint(2, sf::Vector2f(x, y + t * 1.1f));
        punta.setFillColor(c);
        ventana.draw(punta);
    }

    void llaveIcono(float x, float y, float r, sf::Color c) {
        sf::CircleShape d(r, 4);
        d.setOrigin({r, r});
        d.setPosition({x, y});
        d.setFillColor(c);
        ventana.draw(d);
    }

    // ---- personajes ----
    // Científico estilo Pac-Man: la boca se abre y cierra y mira hacia donde camina.
    void dibujarCientifico(float x, float y, float r, int dx, int dy) {
        if (hayImagenes) {                                       // versión con imagen
            float rebote = sin(tAnim * 14.0f) * 1.5f;
            dibujarSprite(texCientifico, x, y + rebote, r * 3.1f, miraIzquierda);
            return;
        }
        float apertura = 0.12f + 0.55f * fabs(sin(tAnim * 12.0f));
        float cara = atan2((float)dy, (float)dx);
        const float DOS_PI = 6.2831853f;
        const int PASOS = 30;

        sf::VertexArray cuerpo(sf::PrimitiveType::TriangleFan);
        cuerpo.append(sf::Vertex{sf::Vector2f(x, y), sf::Color::Yellow, sf::Vector2f(0, 0)});
        for (int i = 0; i <= PASOS; i++) {
            float ang = cara + apertura + (DOS_PI - 2 * apertura) * i / PASOS;
            cuerpo.append(sf::Vertex{sf::Vector2f(x + r * cos(ang), y + r * sin(ang)), sf::Color::Yellow, sf::Vector2f(0, 0)});
        }
        ventana.draw(cuerpo);
    }

    // Guardia estilo fantasma con ojos que miran hacia (mx,my).
    void dibujarGuardia(float x, float y, float r, sf::Color c, float mx, float my, int idx) {
        if (hayImagenes) {                                       // versión con imagen
            brillo(x, y, r, sf::Color(c.r, c.g, c.b, 60));
            float flota = sin(tAnim * 4.0f + idx) * 1.5f;
            dibujarSprite(texGuardia[idx % 4], x, y + flota, r * 3.1f, mx < 0);
            return;
        }
        brillo(x, y, r, sf::Color(c.r, c.g, c.b, 90));
        circulo(x, y - 2, r, c);                         // cabeza
        rect(x - r, y - 2, 2 * r, r + 2, c);             // cuerpo
        for (int i = 0; i < 3; i++)                      // pies ondulados
            circulo(x - r + r / 3.0f + i * (2 * r / 3.0f), y + r, r / 3.0f, c);

        for (int lado = -1; lado <= 1; lado += 2) {      // ojos
            float ox = x + lado * r * 0.4f;
            circulo(ox, y - 3, r * 0.34f, sf::Color::White);
            circulo(ox + mx * r * 0.14f, y - 3 + my * r * 0.14f, r * 0.17f, sf::Color(20, 30, 90));
        }
    }

    // ---- laberinto ----
    void agregarRect(sf::VertexArray& va, float x, float y, float w, float h, sf::Color c) {
        sf::Vertex a{sf::Vector2f(x, y), c, sf::Vector2f(0, 0)};
        sf::Vertex b{sf::Vector2f(x + w, y), c, sf::Vector2f(0, 0)};
        sf::Vertex d{sf::Vector2f(x, y + h), c, sf::Vector2f(0, 0)};
        sf::Vertex e{sf::Vector2f(x + w, y + h), c, sf::Vector2f(0, 0)};
        va.append(a); va.append(b); va.append(d);
        va.append(b); va.append(e); va.append(d);
    }

    // Se ejecuta una sola vez: arma todas las paredes con borde neón.
    void construirParedes() {
        paredes.clear();
        const sf::Color relleno(12, 16, 46);
        const sf::Color neon(80, 150, 255);
        const sf::Color halo(80, 150, 255, 45);

        for (int y = 0; y < FILAS; y++) {
            for (int x = 0; x < COLUMNAS; x++) {
                if (laberinto.obtener(x, y) != '#') continue;
                float px = (float)(MARGEN_X + x * TAM);
                float py = (float)(MARGEN_Y + y * TAM);
                agregarRect(paredes, px, py, TAM, TAM, relleno);

                // borde brillante solo en los lados que tocan un pasillo
                if (!laberinto.esPared(x, y - 1)) { agregarRect(paredes, px, py - 3, TAM, 3, halo); agregarRect(paredes, px, py, TAM, 2, neon); }
                if (!laberinto.esPared(x, y + 1)) { agregarRect(paredes, px, py + TAM, TAM, 3, halo); agregarRect(paredes, px, py + TAM - 2, TAM, 2, neon); }
                if (!laberinto.esPared(x - 1, y)) { agregarRect(paredes, px - 3, py, 3, TAM, halo); agregarRect(paredes, px, py, 2, TAM, neon); }
                if (!laberinto.esPared(x + 1, y)) { agregarRect(paredes, px + TAM, py, 3, TAM, halo); agregarRect(paredes, px + TAM - 2, py, 2, TAM, neon); }
            }
        }
    }

    // ------------------------------------------------------------------
    //  Dibujo
    // ------------------------------------------------------------------
    // alinear: 0 = izquierda (x = margen izq.), 1 = centrado, 2 = derecha (x = margen der.)
    void texto(const string& s, float x, float y, unsigned tam, sf::Color color, int alinear = 0) {
        sf::Text t(fuente, sf::String::fromUtf8(s.begin(), s.end()), tam);   // UTF-8: tildes y ñ
        t.setFillColor(color);
        float w = t.getLocalBounds().size.x;
        if (alinear == 1) x = (ANCHO_VENTANA - w) / 2.0f;
        else if (alinear == 2) x = ANCHO_VENTANA - x - w;

        if (tam >= 24) {                                  // sombra en los títulos
            sf::Text sombra = t;
            sombra.setFillColor(sf::Color(0, 0, 0, 170));
            sombra.setPosition({x + 2, y + 2});
            ventana.draw(sombra);
        }
        t.setPosition({x, y});
        ventana.draw(t);
    }

    void dibujarMenu() {
        degradado(sf::Color(8, 10, 30), sf::Color(40, 14, 58));

        // Pasillo animado: el científico huye del guardia comiendo puntos
        float xPac = fmod(tAnim * 150.0f, ANCHO_VENTANA + 240.0f) - 120.0f;
        float yPas = 345;
        for (int i = 0; i < 26; i++) {
            float xd = 20.0f + i * 30.0f;
            if (xd > xPac + 14) circulo(xd, yPas, 3, sf::Color(240, 220, 150));
        }
        brillo(xPac, yPas, 18, sf::Color(255, 230, 0, 90));
        dibujarCientifico(xPac, yPas, 20, 1, 0);
        dibujarGuardia(xPac - 85, yPas, 20, sf::Color(230, 50, 50), 1, 0, 0);

        float pulso = 0.5f + 0.5f * sin(tAnim * 2.5f);
        texto("EL ÚLTIMO EXPERIMENTO", 0, 50, 42, sf::Color(235, 245, 255), 1);
        rect((ANCHO_VENTANA - 320) / 2.0f, 108, 320, 2, sf::Color(0, 230, 255));

        texto("Un experimento salió mal y el laboratorio se está sellando.\n"
              "Para salir debes abrir la terminal de la puerta principal,\n"
              "cruzar el laberinto de seguridad y esquivar a los guardias.",
              0, 130, 18, sf::Color(190, 200, 215), 1);

        texto("Mueve al científico con  W A S D  o las flechas", 0, 235, 18, sf::Color(0, 230, 255), 1);
        texto("Recoge las 3 llaves para abrir la salida antes de que se acabe el tiempo", 0, 262, 16, sf::Color(0, 230, 255), 1);

        texto("Presiona ENTER para comenzar", 0, 405, 24,
              sf::Color(255, 230, 0, (std::uint8_t)(150 + 105 * pulso)), 1);
        texto("ESC: salir", 0, 460, 14, sf::Color(130, 140, 160), 1);
        ventana.display();
    }

    void dibujarAcertijo() {
        degradado(sf::Color(8, 14, 34), sf::Color(8, 34, 46));
        texto("FASE 1: DESBLOQUEAR LA TERMINAL", 0, 35, 28, sf::Color(0, 230, 255), 1);

        // Pantalla de terminal
        panel(95, 100, 580, 135, sf::Color(4, 10, 16), sf::Color(0, 200, 120));
        texto("> int total = 0;", 125, 125, 22, sf::Color(90, 255, 160));
        texto("> " + acertijo.lineaCiclo(), 125, 172, 19, sf::Color(90, 255, 160));

        texto("¿Cuánto vale total al terminar el ciclo?", 0, 262, 22, sf::Color(255, 230, 0), 1);

        // Caja de respuesta con cursor parpadeante
        panel(ANCHO_VENTANA / 2.0f - 110, 315, 220, 62, sf::Color(4, 10, 16), sf::Color(0, 230, 255));
        string cursor = (fmod(tAnim, 1.0f) < 0.5f) ? "_" : " ";
        texto(respuestaTexto + cursor, 0, 322, 34, sf::Color(90, 255, 160), 1);

        texto("Escribe el número y presiona ENTER. Solo tienes un intento.", 0, 405, 16, sf::Color(200, 210, 220), 1);
        ventana.display();
    }

    void dibujarMapa() {
        rect((float)MARGEN_X, (float)MARGEN_Y, (float)(COLUMNAS * TAM), (float)(FILAS * TAM), sf::Color(6, 8, 20));
        ventana.draw(paredes);

        bool salidaAbierta = cientifico.obtenerLlaves() >= LLAVES_NECESARIAS;
        float pulso = 0.5f + 0.5f * sin(tAnim * 5.0f);

        // Puntos, llaves y salida
        for (int y = 0; y < FILAS; y++) {
            for (int x = 0; x < COLUMNAS; x++) {
                char c = laberinto.obtener(x, y);
                sf::Vector2f p = aPantalla((float)x, (float)y);

                if (c == '.') {
                    float r = 2.6f + 0.6f * sin(tAnim * 4.0f + x + y);
                    circulo(p.x, p.y, r, sf::Color(240, 220, 150));
                } else if (c == 'K') {
                    brillo(p.x, p.y, 8, sf::Color(0, 230, 255, 120));
                    if (hayImagenes) {
                        dibujarSprite(texLlave, p.x, p.y + sin(tAnim * 3.0f + x) * 2.0f, 34);
                    } else {
                        sf::CircleShape llave(9, 4);
                        llave.setOrigin({9.f, 9.f});
                        llave.setPosition(p);
                        llave.setRotation(sf::degrees(tAnim * 90.0f));
                        llave.setFillColor(sf::Color(0, 230, 255));
                        ventana.draw(llave);
                    }
                } else if (c == 'E') {
                    float px = p.x - TAM / 2.0f, py = p.y - TAM / 2.0f;
                    if (hayImagenes) {
                        if (salidaAbierta) brillo(p.x, p.y, 10 + 3 * pulso, sf::Color(60, 255, 130, 120));
                        dibujarSprite(salidaAbierta ? texPuertaAbierta : texPuertaCerrada, p.x, p.y, TAM + 2.0f);
                    } else if (salidaAbierta) {
                        brillo(p.x, p.y, 10 + 3 * pulso, sf::Color(60, 255, 130, 140));
                        panel(px + 2, py + 2, TAM - 4, TAM - 4, sf::Color(30, 190, 90), sf::Color(170, 255, 200));
                    } else {
                        panel(px + 2, py + 2, TAM - 4, TAM - 4, sf::Color(90, 20, 28), sf::Color(200, 60, 70));
                    }
                }
            }
        }

        // Guardias (cada uno de un color; sus ojos siguen al científico)
        const sf::Color colores[4] = {
            sf::Color(230, 50, 50), sf::Color(240, 90, 200),
            sf::Color(60, 200, 230), sf::Color(250, 150, 30)
        };
        for (size_t i = 0; i < visGuardias.size(); i++) {
            sf::Vector2f p = aPantalla(visGuardias[i].x, visGuardias[i].y);
            float mx = visJugador.x - visGuardias[i].x;
            float my = visJugador.y - visGuardias[i].y;
            float largo = sqrt(mx * mx + my * my);
            if (largo > 0.01f) { mx /= largo; my /= largo; } else { mx = my = 0; }
            dibujarGuardia(p.x, p.y, 11.5f, colores[i % 4], mx, my, (int)i);
        }

        // Científico (parpadea mientras está protegido)
        bool visible = invulnerable <= 0 || fmod(invulnerable * 8.0f, 2.0f) < 1.0f;
        if (visible) {
            sf::Vector2f p = aPantalla(visJugador.x, visJugador.y);
            brillo(p.x, p.y, 11, sf::Color(255, 230, 0, 110));
            dibujarCientifico(p.x, p.y, 11.5f, mirarX, mirarY);
        }
    }

    void dibujarJuego() {
        degradado(sf::Color(10, 12, 32), sf::Color(24, 12, 42));

        // ---- Panel superior (HUD) ----
        rect(0, 0, (float)ANCHO_VENTANA, 84, sf::Color(0, 0, 0, 110));
        texto("EL ÚLTIMO EXPERIMENTO", 10, 6, 24, sf::Color(235, 245, 255));

        int seg = (int)ceil(max(tiempoRestante, 0.0f));
        float fraccion = max(tiempoRestante, 0.0f) / TIEMPO_LIMITE;
        sf::Color colorTiempo = fraccion > 0.5f ? sf::Color(60, 220, 110)
                              : fraccion > 0.2f ? sf::Color(255, 220, 0)
                                                : sf::Color(255, 70, 70);
        texto("TIEMPO " + to_string(seg), 10, 44, 20, colorTiempo);

        for (int i = 0; i < VIDAS_INICIALES; i++)        // corazones
            corazon(215.0f + i * 30.0f, 54, 7, i < cientifico.obtenerVidas() ? sf::Color(235, 60, 80) : sf::Color(60, 60, 80));

        for (int i = 0; i < LLAVES_NECESARIAS; i++)      // llaves
            llaveIcono(345.0f + i * 26.0f, 55, 8, i < cientifico.obtenerLlaves() ? sf::Color(0, 230, 255) : sf::Color(50, 60, 90));

        texto("PUNTOS " + to_string(cientifico.obtenerPuntos()), 10, 44, 20, sf::Color(240, 220, 150), 2);

        // barra de tiempo
        rect((float)MARGEN_X, 76, (float)(COLUMNAS * TAM), 6, sf::Color(30, 36, 60));
        rect((float)MARGEN_X, 76, COLUMNAS * TAM * fraccion, 6, colorTiempo);

        dibujarMapa();

        if (destelloCaptura > 0)
            rect(0, 0, (float)ANCHO_VENTANA, (float)ALTO_VENTANA,
                 sf::Color(255, 30, 30, (std::uint8_t)min(130.0f, destelloCaptura * 220.0f)));

        if (tiempoMensaje > 0) {
            float yMsg = (float)(MARGEN_Y + FILAS * TAM + 8);
            rect((float)MARGEN_X, yMsg, (float)(COLUMNAS * TAM), 32, sf::Color(0, 0, 0, 130));
            texto(mensaje, 0, yMsg + 4, 18, sf::Color(255, 230, 0), 1);
        }
        ventana.display();
    }

    void dibujarFinal() {
        string titulo, historia;
        sf::Color color;

        switch (tipoFinal) {
        case F_ACERTIJO:
            titulo = "FINAL 1: TERMINAL BLOQUEADA"; color = sf::Color(230, 60, 60);
            historia = "Tu respuesta fue incorrecta.\nLa terminal selló la puerta y el gas llenó la sala.\nNunca llegaste al laberinto.";
            break;
        case F_TIEMPO:
            titulo = "FINAL 2: SE AGOTÓ EL TIEMPO"; color = sf::Color(240, 150, 40);
            historia = "El contador llegó a cero.\nLas compuertas de titanio se cerraron\ny quedaste atrapado en el laboratorio.";
            break;
        case F_ATRAPADO:
            titulo = "FINAL 3: CAPTURADO"; color = sf::Color(200, 90, 240);
            historia = "Los guardias te atraparon por última vez.\nTe llevaron de vuelta al núcleo del experimento...";
            break;
        default:
            titulo = "FINAL BUENO: ¡ESCAPASTE!"; color = sf::Color(60, 220, 110);
            historia = "Abriste la puerta y cruzaste la salida.\nEl laboratorio queda atrás.\n¡Eres libre!";
            break;
        }

        // Fondo teñido con el color del final
        degradado(sf::Color(color.r / 10, color.g / 10, color.b / 10),
                  sf::Color(color.r / 5, color.g / 5, color.b / 5));

        // Confeti solo en el final bueno
        if (tipoFinal == F_ESCAPE) {
            const sf::Color conf[4] = { sf::Color(255, 230, 0), sf::Color(60, 220, 110),
                                        sf::Color(0, 230, 255), sf::Color(240, 90, 200) };
            for (int i = 0; i < 45; i++) {
                float x = fmod(i * 97.0f, (float)ANCHO_VENTANA) + 12 * sin(tAnim * 2 + i);
                float y = fmod(tAnim * 70.0f + i * 53.0f, ALTO_VENTANA + 20.0f) - 10;
                rect(x, y, 6, 9, conf[i % 4]);
            }
        }

        panel(70, 50, ANCHO_VENTANA - 140, 380, sf::Color(0, 0, 0, 215), color);
        texto(titulo, 0, 80, 34, color, 1);
        rect((ANCHO_VENTANA - 300) / 2.0f, 130, 300, 2, color);
        texto(historia, 0, 160, 20, sf::Color(240, 245, 250), 1);

        string resumen = "Puntos: " + to_string(cientifico.obtenerPuntos());
        if (tipoFinal == F_ESCAPE) resumen += "   (incluye bono por tiempo: " + to_string(bonoFinal) + ")";
        texto(resumen, 0, 305, 20, sf::Color(255, 230, 0), 1);
        texto("R: jugar de nuevo        ESC: salir", 0, 375, 18, sf::Color(200, 210, 220), 1);
        ventana.display();
    }

    // Busca una fuente disponible en el sistema.
    bool cargarFuente() {
        const char* rutas[] = {
            "arial.ttf",
            "C:/Windows/Fonts/arial.ttf",
            "/System/Library/Fonts/Supplemental/Arial.ttf",
            "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
            "/usr/share/fonts/TTF/DejaVuSans.ttf"
        };
        streambuf* original = sf::err().rdbuf(nullptr);   // oculta avisos de rutas que no existen
        bool encontrada = false;
        for (const char* r : rutas) {
            if (fuente.openFromFile(r)) { encontrada = true; break; }
        }
        sf::err().rdbuf(original);
        return encontrada;
    }

public:
    Juego()
        : ventana(sf::VideoMode({ANCHO_VENTANA, ALTO_VENTANA}), "El último experimento"),
          estado(MENU), tipoFinal(F_ACERTIJO), tiempoRestante(TIEMPO_LIMITE),
          invulnerable(0), acumCientifico(0), acumGuardias(0),
          pendDx(0), pendDy(0), tiempoMensaje(0), bonoFinal(0),
          tAnim(0), visJugador(0.f, 0.f), mirarX(1), mirarY(0), destelloCaptura(0),
          paredes(sf::PrimitiveType::Triangles), hayImagenes(false), miraIzquierda(false) {

        ventana.setFramerateLimit(60);
        ventana.setKeyRepeatEnabled(false);   // un KeyPressed por pulsación
        srand((unsigned)time(nullptr));
        laberinto.cargar();
        construirParedes();
        cargarImagenes();

        if (!cargarFuente()) {
            cerr << "No se encontró ninguna fuente. Copia arial.ttf junto al programa." << endl;
            ventana.close();
        }
        if (!laberinto.mapaValido()) {
            cerr << "Error: el mapa no permite llegar a la salida y a las llaves." << endl;
            ventana.close();
        }
    }

    void ejecutar() {
        sf::Clock reloj;
        while (ventana.isOpen()) {
            float dt = reloj.restart().asSeconds();
            if (dt > 0.1f) dt = 0.1f;    // evita saltos grandes si la ventana se congela

            tAnim += dt;
            if (destelloCaptura > 0) destelloCaptura -= dt;

            procesarEventos();
            actualizar(dt);
            if (estado == JUEGO) animarVisual(dt);

            switch (estado) {
            case MENU:     dibujarMenu();     break;
            case ACERTIJO: dibujarAcertijo(); break;
            case JUEGO:    dibujarJuego();    break;
            case FINAL:    dibujarFinal();    break;
            }
        }
    }
};

int main() {
    Juego juego;
    juego.ejecutar();
    return 0;
}
