// =============================================================================
//  Laboratorio de Cinemática 3D  -  Tutorial 2, Hands-on 4
//  Interacción Humano Computador  -  C++17 + raylib 6.0
//
//  Referencia académica: repositorio hci-2026B del Dr. José Antonio Aviña
//  Méndez (raylib/src/3D/animation). De ahí se toman las ideas de LERP,
//  Smoothstep, fmodf, seno/coseno y cámara orbital; esta es una
//  implementación propia.
//
//  Flujo común de las tres escenas:
//      t  ->  u = fmodf(t, T)/T  ->  s = u  o  smoothstep(u)  ->  posición
//
//  Ejecutar  "cinematica.exe --pruebas"  para verificar los cálculos.
// =============================================================================
#include "raylib.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

// =============================================================================
// 1. PARÁMETROS
// =============================================================================
const float PERIODO    = 4.0f;                // T [s] (en el lineal: un recorrido)
const float FRECUENCIA = 1.0f / PERIODO;      // f = 1/T [Hz]
const float OMEGA      = 2.0f * PI / PERIODO; // w = 2*PI*f [rad/s]

const Vector3 P0 = { -4.0f, 1.0f, -3.0f };    // Inicio del recorrido lineal
const Vector3 P1 = {  4.0f, 3.0f,  3.0f };    // Fin del recorrido lineal

// Dirección horizontal unitaria, perpendicular al recorrido: separa los carriles
const Vector3 NORMAL_CARRIL = { -0.6f, 0.0f, 0.8f };
const float SEPARACION_CARRIL = 1.25f;
const float CARRIL_UNIFORME   =  1.0f;
const float CARRIL_SUAVE      = -1.0f;

const float AMPLITUD     = 4.0f;              // A del movimiento oscilatorio
const float RADIO        = 4.5f;              // R del movimiento orbital
const float ALTURA_BASE  = 1.0f;              // Altura de las escenas 2 y 3
const float ALTURA_SUAVE = 3.2f;              // La variante se eleva solo para verla
const float PASO_MANUAL  = 0.25f;             // Avance con la tecla N [s]

// =============================================================================
// 2. CÁLCULOS (funciones puras: no dibujan ni leen el teclado)
// =============================================================================

// Progreso cíclico u en [0, 1)
float progresoCiclo(float t, float periodo)
{
    if (periodo <= 0.0f) return 0.0f;         // Evita dividir por cero
    float resto = fmodf(t, periodo);
    if (resto < 0.0f) resto += periodo;       // fmodf conserva el signo de t
    float u = resto / periodo;
    return (u < 1.0f) ? u : 0.0f;
}

// Easing cúbico: s = 3u^2 - 2u^3
float smoothstep(float u)
{
    return u * u * (3.0f - 2.0f * u);
}

// ds/du = 6u(1 - u)
float derivadaSmoothstep(float u)
{
    return 6.0f * u * (1.0f - u);
}

// Parámetro que usa la posición: u (original) o smoothstep(u) (suavizado)
float parametro(float u, bool suavizado)
{
    return suavizado ? smoothstep(u) : u;
}

// ds/dt, necesario para la rapidez
float derivadaParametro(float u, bool suavizado)
{
    return (suavizado ? derivadaSmoothstep(u) : 1.0f) / PERIODO;
}

// Lineal: P = P0 + (P1 - P0) * s
Vector3 posLineal(Vector3 inicio, Vector3 fin, float s)
{
    return { inicio.x + (fin.x - inicio.x) * s,
             inicio.y + (fin.y - inicio.y) * s,
             inicio.z + (fin.z - inicio.z) * s };
}

// Traslada un extremo a su carril (lado = +1 o -1)
Vector3 puntoCarril(Vector3 p, float lado)
{
    float d = lado * SEPARACION_CARRIL;
    return { p.x + NORMAL_CARRIL.x * d,
             p.y + NORMAL_CARRIL.y * d,
             p.z + NORMAL_CARRIL.z * d };
}

float distancia(Vector3 a, Vector3 b)
{
    float dx = b.x - a.x, dy = b.y - a.y, dz = b.z - a.z;
    return sqrtf(dx * dx + dy * dy + dz * dz);
}

float rapidezLineal(float u, bool suavizado)
{
    return distancia(P0, P1) * derivadaParametro(u, suavizado);
}

// Oscilatorio: x = A * sin(2*PI*s)
Vector3 posOscilatoria(float s)
{
    return { AMPLITUD * sinf(2.0f * PI * s), ALTURA_BASE, 0.0f };
}

float rapidezOscilatoria(float u, bool suavizado)
{
    float s = parametro(u, suavizado);
    return fabsf(AMPLITUD * 2.0f * PI * cosf(2.0f * PI * s) * derivadaParametro(u, suavizado));
}

// Solo para el movimiento armónico simple: a = -w^2 * x
float aceleracionMAS(float x)
{
    return -OMEGA * OMEGA * x;
}

// Orbital: x = R * cos(2*PI*s),  z = R * sin(2*PI*s)
Vector3 posOrbital(float s)
{
    float theta = 2.0f * PI * s;
    return { RADIO * cosf(theta), ALTURA_BASE, RADIO * sinf(theta) };
}

float rapidezOrbital(float u, bool suavizado)
{
    return RADIO * 2.0f * PI * derivadaParametro(u, suavizado);
}

// Solo para el circular uniforme: a_c = w^2 * R
float aceleracionCentripeta()
{
    return OMEGA * OMEGA * RADIO;
}

// =============================================================================
// 3. ESTADO DE LA SIMULACIÓN (lógica de controles, independiente de raylib)
// =============================================================================
struct Estado {
    int    escena = 1;
    double tiempo = 0.0;
    bool   pausa  = false;
    bool   easing = false;   // Variante suavizada en las escenas 2 y 3
};

struct Entrada {
    int  escena    = 0;      // 0 = sin cambio
    bool pausar    = false;
    bool reiniciar = false;
    bool paso      = false;
    bool easing    = false;
};

void actualizarEstado(Estado &e, const Entrada &in, float dt)
{
    const bool nuevaEscena = in.escena >= 1 && in.escena <= 3;
    if (nuevaEscena) { e.escena = in.escena; e.tiempo = 0.0; }

    // R: vuelve a t = 0 y pausa, para poder observar el estado inicial
    if (in.reiniciar) { e.tiempo = 0.0; e.pausa = true; return; }

    if (in.pausar) e.pausa = !e.pausa;
    if (in.easing && e.escena != 1) e.easing = !e.easing;

    // El primer fotograma de la escena seleccionada conserva t = 0.
    if (nuevaEscena) return;

    if (!e.pausa)      e.tiempo += dt;
    else if (in.paso)  e.tiempo += PASO_MANUAL;
}

// =============================================================================
// 4. CÁMARA Y ENTRADA
// =============================================================================
struct CamaraOrbital {
    float angulo = 1.95f;    // [rad] alrededor del eje Y
    float radio  = 13.5f;    // Distancia horizontal al centro
    float altura = 11.5f;
};

float limitar(float v, float minimo, float maximo)
{
    return fminf(fmaxf(v, minimo), maximo);
}

Camera3D construirCamara(const CamaraOrbital &c)
{
    Camera3D cam = {};
    cam.position   = { cosf(c.angulo) * c.radio, c.altura, sinf(c.angulo) * c.radio };
    cam.target     = { 0.0f, 1.2f, 0.0f };
    cam.up         = { 0.0f, 1.0f, 0.0f };
    cam.fovy       = 45.0f;
    cam.projection = CAMERA_PERSPECTIVE;
    return cam;
}

// Funciona también en pausa. dt se acota para evitar saltos al mover la ventana.
void controlarCamara(CamaraOrbital &c, float dt)
{
    dt = fminf(dt, 0.1f);

    if (IsKeyDown(KEY_LEFT))  c.angulo -= 1.5f * dt;
    if (IsKeyDown(KEY_RIGHT)) c.angulo += 1.5f * dt;
    if (IsKeyDown(KEY_UP))    c.radio  -= 10.0f * dt;
    if (IsKeyDown(KEY_DOWN))  c.radio  += 10.0f * dt;
    if (IsKeyDown(KEY_W))     c.altura += 8.0f * dt;
    if (IsKeyDown(KEY_S))     c.altura -= 8.0f * dt;
    if (IsKeyPressed(KEY_C))  c = CamaraOrbital();

    c.angulo = fmodf(c.angulo, 2.0f * PI);
    c.radio  = limitar(c.radio, 7.0f, 35.0f);
    c.altura = limitar(c.altura, 1.5f, 25.0f);
}

Entrada leerEntrada()
{
    Entrada in;
    if (IsKeyPressed(KEY_ONE))   in.escena = 1;
    if (IsKeyPressed(KEY_TWO))   in.escena = 2;
    if (IsKeyPressed(KEY_THREE)) in.escena = 3;
    in.pausar    = IsKeyPressed(KEY_SPACE);
    in.reiniciar = IsKeyPressed(KEY_R);
    in.paso      = IsKeyPressed(KEY_N);
    in.easing    = IsKeyPressed(KEY_E);
    return in;
}

// =============================================================================
// 5. DIBUJO 3D
// =============================================================================
const Color COLOR_UNIFORME  = {   0, 121, 241, 255 };   // Azul
const Color COLOR_SUAVE     = {   0, 140,  70, 255 };   // Verde: siempre = easing
const Color COLOR_OSCILA    = { 135,  60, 190, 255 };   // Morado
const Color COLOR_ORBITA    = { 230, 120,   0, 255 };   // Naranja
const Color COLOR_CENTRO    = { 110, 120, 135, 255 };
const Color COLOR_TEXTO     = {  35,  42,  55, 255 };
const Color COLOR_SUAVETEXT = {  95, 105, 120, 255 };
const Color COLOR_FONDO     = { 246, 247, 250, 255 };
const Color COLOR_PANEL     = { 255, 255, 255, 255 };
const Color COLOR_BORDE     = { 214, 219, 228, 255 };
const Color COLOR_CABECERA  = {  24,  36,  64, 255 };

void escenaLineal(float t)
{
    float u = progresoCiclo(t, PERIODO);

    Vector3 a1 = puntoCarril(P0, CARRIL_UNIFORME), b1 = puntoCarril(P1, CARRIL_UNIFORME);
    Vector3 a2 = puntoCarril(P0, CARRIL_SUAVE),    b2 = puntoCarril(P1, CARRIL_SUAVE);

    // Trayectorias y extremos (esfera pequeña = inicio, cubo pequeño = fin)
    DrawLine3D(a1, b1, COLOR_UNIFORME);
    DrawLine3D(a2, b2, COLOR_SUAVE);
    DrawSphere(a1, 0.14f, COLOR_UNIFORME);
    DrawSphere(a2, 0.14f, COLOR_SUAVE);
    DrawCube(b1, 0.24f, 0.24f, 0.24f, COLOR_UNIFORME);
    DrawCube(b2, 0.24f, 0.24f, 0.24f, COLOR_SUAVE);

    Vector3 esfera = posLineal(a1, b1, parametro(u, false));
    Vector3 cubo   = posLineal(a2, b2, parametro(u, true));

    DrawSphere(esfera, 0.65f, COLOR_UNIFORME);
    DrawSphereWires(esfera, 0.66f, 8, 12, DARKBLUE);
    DrawCube(cubo, 1.1f, 1.1f, 1.1f, COLOR_SUAVE);
    DrawCubeWires(cubo, 1.11f, 1.11f, 1.11f, DARKGREEN);
}

// DrawCylinder usa la BASE como referencia: se resta media altura
void dibujarCilindro(Vector3 centro, Color color, bool soloAlambre)
{
    const float alto = 1.4f, r = 0.6f;
    Vector3 base = { centro.x, centro.y - alto / 2.0f, centro.z };
    if (!soloAlambre) DrawCylinder(base, r, r, alto, 20, color);
    DrawCylinderWires(base, r, r, alto, 20, soloAlambre ? color : DARKPURPLE);
}

void dibujarCono(Vector3 centro, Color color, bool soloAlambre)
{
    const float alto = 1.4f, r = 0.65f;
    Vector3 base = { centro.x, centro.y - alto / 2.0f, centro.z };
    if (!soloAlambre) DrawCylinder(base, 0.0f, r, alto, 20, color);
    DrawCylinderWires(base, 0.0f, r, alto, 20, soloAlambre ? color : BROWN);
}

void escenaOscilatoria(float t, bool easing)
{
    float u = progresoCiclo(t, PERIODO);

    // Trayectoria, equilibrio y extremos de amplitud
    DrawLine3D({ -AMPLITUD, ALTURA_BASE, 0.0f }, { AMPLITUD, ALTURA_BASE, 0.0f }, COLOR_OSCILA);
    for (int i = -1; i <= 1; i++) {
        float x = i * AMPLITUD;
        DrawLine3D({ x, 0.0f, 0.0f }, { x, 2.2f, 0.0f }, COLOR_CENTRO);
        DrawSphere({ x, 0.0f, 0.0f }, 0.12f, COLOR_CENTRO);
    }

    dibujarCilindro(posOscilatoria(parametro(u, false)), COLOR_OSCILA, false);

    if (easing) {
        Vector3 v = posOscilatoria(parametro(u, true));
        v.y = ALTURA_SUAVE;
        DrawLine3D({ -AMPLITUD, ALTURA_SUAVE, 0.0f }, { AMPLITUD, ALTURA_SUAVE, 0.0f }, COLOR_SUAVE);
        dibujarCilindro(v, COLOR_SUAVE, true);
    }
}

void dibujarCircunferencia(float altura, Color color)
{
    // DrawCircle3D dibuja en XY; girar 90 grados en X la lleva al plano XZ
    DrawCircle3D({ 0.0f, altura, 0.0f }, RADIO, { 1.0f, 0.0f, 0.0f }, 90.0f, color);
}

void escenaOrbital(float t, bool easing)
{
    float u = progresoCiclo(t, PERIODO);
    Vector3 centro = { 0.0f, ALTURA_BASE, 0.0f };
    Vector3 cono = posOrbital(parametro(u, false));

    DrawSphere(centro, 0.6f, COLOR_CENTRO);
    DrawSphereWires(centro, 0.61f, 8, 12, DARKGRAY);
    dibujarCircunferencia(ALTURA_BASE, COLOR_ORBITA);
    DrawLine3D(centro, cono, COLOR_TEXTO);                    // Radio orbital
    dibujarCono(cono, COLOR_ORBITA, false);

    if (easing) {
        Vector3 v = posOrbital(parametro(u, true));
        v.y = ALTURA_SUAVE;
        Vector3 centroSuave = { 0.0f, ALTURA_SUAVE, 0.0f };
        DrawLine3D(centro, centroSuave, COLOR_CENTRO);
        dibujarCircunferencia(ALTURA_SUAVE, COLOR_SUAVE);
        DrawLine3D(centroSuave, v, COLOR_SUAVE);
        dibujarCono(v, COLOR_SUAVE, true);
    }
}

// =============================================================================
// 6. INTERFAZ 2D
// =============================================================================
const int ANCHO = 1280, ALTO = 720;
const int CABECERA = 64, PIE = 72, PANEL = 410;
const int VISTA_W = ANCHO - PANEL, VISTA_H = ALTO - CABECERA - PIE;

// Reduce el tamaño si el texto no cabe en el ancho disponible
void texto(const char *msg, int x, int y, int tam, Color color, int anchoMax)
{
    while (tam > 10 && MeasureText(msg, tam) > anchoMax) tam--;
    DrawText(msg, x, y, tam, color);
}

// Etiqueta anclada a un punto 3D, dibujada sobre la vista
void etiqueta(const char *msg, Vector3 p, const Camera3D &cam, Color color)
{
    // No dibujar puntos situados detrás de la cámara
    float frente = (p.x - cam.position.x) * (cam.target.x - cam.position.x)
                 + (p.y - cam.position.y) * (cam.target.y - cam.position.y)
                 + (p.z - cam.position.z) * (cam.target.z - cam.position.z);
    if (frente <= 0.0f) return;

    Vector2 q = GetWorldToScreenEx(p, cam, VISTA_W, VISTA_H);
    int ancho = MeasureText(msg, 20);
    int x = (int)q.x - ancho / 2;
    int y = CABECERA + (int)q.y - 10;
    DrawRectangle(x - 5, y - 3, ancho + 10, 26, Fade(WHITE, 0.88f));
    DrawText(msg, x, y, 20, color);
}

Vector3 arriba(Vector3 p, float dy) { return { p.x, p.y + dy, p.z }; }

void etiquetasEscena(const Estado &e, const Camera3D &cam)
{
    float u = progresoCiclo((float)e.tiempo, PERIODO);

    if (e.escena == 1) {
        Vector3 a1 = puntoCarril(P0, CARRIL_UNIFORME), b1 = puntoCarril(P1, CARRIL_UNIFORME);
        Vector3 a2 = puntoCarril(P0, CARRIL_SUAVE),    b2 = puntoCarril(P1, CARRIL_SUAVE);
        // Los extremos se rotulan por fuera del recorrido para no tapar figuras
        const Vector3 d = { 1.3f * 0.8f, 0.0f, 1.3f * 0.6f };
        etiqueta("P0",  { a1.x - d.x, a1.y, a1.z - d.z }, cam, COLOR_UNIFORME);
        etiqueta("P1",  { b1.x + d.x, b1.y, b1.z + d.z }, cam, COLOR_UNIFORME);
        etiqueta("P0'", { a2.x - d.x, a2.y, a2.z - d.z }, cam, COLOR_SUAVE);
        etiqueta("P1'", { b2.x + d.x, b2.y, b2.z + d.z }, cam, COLOR_SUAVE);
        etiqueta("Uniforme", arriba(posLineal(a1, b1, u), -1.2f), cam, COLOR_UNIFORME);
        etiqueta("Smoothstep", arriba(posLineal(a2, b2, smoothstep(u)), 1.4f), cam, COLOR_SUAVE);
    } else if (e.escena == 2) {
        etiqueta("-A", { -AMPLITUD, -0.45f, 0.0f }, cam, COLOR_TEXTO);
        etiqueta("Equilibrio", { 0.0f, -0.45f, 0.0f }, cam, COLOR_TEXTO);
        etiqueta("+A", { AMPLITUD, -0.45f, 0.0f }, cam, COLOR_TEXTO);
        etiqueta("MAS", arriba(posOscilatoria(u), 1.15f), cam, COLOR_OSCILA);
        if (e.easing) {
            Vector3 v = posOscilatoria(smoothstep(u));
            v.y = ALTURA_SUAVE + 1.15f;
            etiqueta("Easing (no es MAS)", v, cam, COLOR_SUAVE);
        }
    } else {
        Vector3 cono = posOrbital(u);
        etiqueta("R = 4.5", { cono.x * 0.45f, ALTURA_BASE, cono.z * 0.45f }, cam, COLOR_TEXTO);
        etiqueta("MCU", arriba(cono, 1.2f), cam, COLOR_ORBITA);
        if (e.easing) {
            Vector3 v = posOrbital(smoothstep(u));
            v.y = ALTURA_SUAVE + 1.15f;
            etiqueta("Easing (no uniforme)", v, cam, COLOR_SUAVE);
        }
    }
}

// Escritura línea por línea dentro del panel lateral
struct Columna {
    int x, y, ancho;
    void titulo(const char *s) {
        y += 8;
        texto(s, x, y, 20, COLOR_CABECERA, ancho);
        DrawRectangle(x, y + 23, ancho, 1, COLOR_BORDE);
        y += 30;
    }
    void linea(const char *s, Color c = COLOR_TEXTO) {
        texto(s, x, y, 20, c, ancho);
        y += 23;
    }
};

void panelLineal(Columna &c, const Estado &e)
{
    float t = (float)e.tiempo;
    float u = progresoCiclo(t, PERIODO);
    float s = smoothstep(u);
    Vector3 a = posLineal(puntoCarril(P0, CARRIL_UNIFORME), puntoCarril(P1, CARRIL_UNIFORME), u);
    Vector3 b = posLineal(puntoCarril(P0, CARRIL_SUAVE), puntoCarril(P1, CARRIL_SUAVE), s);

    c.titulo("Modelo");
    c.linea("u = fmodf(t, T) / T");
    c.linea("P = P0 + (P1 - P0) * s");
    c.linea("Esfera (uniforme): s = u", COLOR_UNIFORME);
    c.linea("Cubo: s = u*u*(3 - 2u)", COLOR_SUAVE);

    c.titulo("Parámetros");
    c.linea(TextFormat("T = %.0f s    |P1 - P0| = %.3f u", PERIODO, distancia(P0, P1)));
    c.linea("P0(-4, 1, -3)    P1(4, 3, 3)");
    c.linea("Carriles: P0 y P1 desplazados", COLOR_SUAVETEXT);

    c.titulo("En vivo");
    c.linea(TextFormat("t = %.2f s    u = %.3f", t, u));
    c.linea(TextFormat("Esfera: (%.2f, %.2f, %.2f)", a.x, a.y, a.z), COLOR_UNIFORME);
    c.linea(TextFormat("  v = %.3f u/s", rapidezLineal(u, false)), COLOR_UNIFORME);
    c.linea(TextFormat("Cubo: (%.2f, %.2f, %.2f)", b.x, b.y, b.z), COLOR_SUAVE);
    c.linea(TextFormat("  v = %.3f u/s    s = %.3f", rapidezLineal(u, true), s), COLOR_SUAVE);

    c.titulo("Observa");
    c.linea("Carriles paralelos de igual longitud.");
    c.linea("El cubo tiene rapidez variable.");
    c.linea("El salto P1 -> P0 cada 4 s es el", MAROON);
    c.linea("reinicio de la animación (fmodf),", MAROON);
    c.linea("no un movimiento físico.", MAROON);
}

void panelOscilatorio(Columna &c, const Estado &e)
{
    float t = (float)e.tiempo;
    float u = progresoCiclo(t, PERIODO);
    float x = posOscilatoria(u).x;

    c.titulo("Modelo (MAS)");
    c.linea("x = A * sin(2*PI*s),  s = u", COLOR_OSCILA);
    c.linea("Equivale a x = A * sin(w*t)");
    c.linea("v = A*w*cos(w*t),  a = -w²*x");

    c.titulo("Parámetros");
    c.linea(TextFormat("A = %.0f u    T = %.0f s", AMPLITUD, PERIODO));
    c.linea(TextFormat("f = %.2f Hz    w = %.3f rad/s", FRECUENCIA, OMEGA));
    c.linea(TextFormat("v máx = %.3f u/s", AMPLITUD * OMEGA));
    c.linea(TextFormat("a máx = %.3f u/s²", AMPLITUD * OMEGA * OMEGA));

    c.titulo("En vivo");
    c.linea(TextFormat("t = %.2f s    u = %.3f", t, u));
    c.linea(TextFormat("x = %.3f u", x), COLOR_OSCILA);
    c.linea(TextFormat("rapidez = %.3f u/s", rapidezOscilatoria(u, false)), COLOR_OSCILA);
    c.linea(TextFormat("a = %.3f u/s²", aceleracionMAS(x)), COLOR_OSCILA);

    c.titulo(e.easing ? "Easing ACTIVO [E]" : "Easing apagado [E]");
    if (e.easing) {
        float s = smoothstep(u);
        c.linea(TextFormat("s = %.3f    x = %.3f u", s, posOscilatoria(s).x), COLOR_SUAVE);
        c.linea(TextFormat("rapidez = %.3f u/s", rapidezOscilatoria(u, true)), COLOR_SUAVE);
        c.linea("La variante NO es MAS.", MAROON);
        c.linea("Se dibuja elevada para verla.", COLOR_SUAVETEXT);
    } else {
        c.linea("Pulsa E para comparar con");
        c.linea("s = smoothstep(u).");
    }
}

void panelOrbital(Columna &c, const Estado &e)
{
    float t = (float)e.tiempo;
    float u = progresoCiclo(t, PERIODO);
    Vector3 p = posOrbital(u);

    c.titulo("Modelo (circular uniforme)");
    c.linea("theta = 2*PI*s,  s = u", COLOR_ORBITA);
    c.linea("x = R*cos(theta)");
    c.linea("z = R*sin(theta)");

    c.titulo("Parámetros");
    c.linea(TextFormat("R = %.1f u    T = %.0f s", RADIO, PERIODO));
    c.linea(TextFormat("f = %.2f Hz    w = %.3f rad/s", FRECUENCIA, OMEGA));
    c.linea(TextFormat("v = w*R = %.3f u/s", OMEGA * RADIO));
    c.linea(TextFormat("a_c = w²*R = %.3f u/s²", aceleracionCentripeta()));

    c.titulo("En vivo");
    c.linea(TextFormat("t = %.2f s    u = %.3f", t, u));
    c.linea(TextFormat("x = %.3f    z = %.3f", p.x, p.z), COLOR_ORBITA);
    c.linea(TextFormat("x² + z² = %.3f", p.x * p.x + p.z * p.z), COLOR_ORBITA);

    c.titulo(e.easing ? "Easing ACTIVO [E]" : "Easing apagado [E]");
    if (e.easing) {
        Vector3 q = posOrbital(smoothstep(u));
        c.linea(TextFormat("x = %.3f    z = %.3f", q.x, q.z), COLOR_SUAVE);
        c.linea(TextFormat("rapidez = %.3f u/s", rapidezOrbital(u, true)), COLOR_SUAVE);
        c.linea("NO es circular uniforme.", MAROON);
        c.linea("Se dibuja elevada para verla.", COLOR_SUAVETEXT);
    } else {
        c.linea("Pulsa E para comparar con");
        c.linea("s = smoothstep(u).");
    }
    c.linea("Modelo cinemático: sin gravedad.", COLOR_SUAVETEXT);
}

void dibujarInterfaz(const Estado &e)
{
    // Cabecera y pestañas
    DrawRectangle(0, 0, ANCHO, CABECERA, COLOR_CABECERA);
    DrawText("Laboratorio de Cinemática 3D", 18, 18, 30, WHITE);

    const char *nombres[3] = { "1  Lineal", "2  Oscilatorio", "3  Orbital" };
    int x = 530;
    for (int i = 0; i < 3; i++) {
        bool activa = (e.escena == i + 1);
        DrawRectangle(x, 14, 170, 36, activa ? WHITE : Fade(WHITE, 0.12f));
        DrawText(nombres[i], x + 14, 22, 20, activa ? COLOR_CABECERA : WHITE);
        x += 180;
    }
    DrawText(e.pausa ? "EN PAUSA" : "EN MARCHA", 1115, 22, 20, e.pausa ? GOLD : LIME);

    // Panel lateral
    DrawRectangle(VISTA_W, CABECERA, PANEL, VISTA_H, COLOR_PANEL);
    DrawRectangle(VISTA_W, CABECERA, 1, VISTA_H, COLOR_BORDE);
    Columna c = { VISTA_W + 18, CABECERA + 2, PANEL - 36 };
    if (e.escena == 1)      panelLineal(c, e);
    else if (e.escena == 2) panelOscilatorio(c, e);
    else                    panelOrbital(c, e);

    // Controles
    int y = ALTO - PIE;
    DrawRectangle(0, y, ANCHO, PIE, COLOR_PANEL);
    DrawRectangle(0, y, ANCHO, 1, COLOR_BORDE);
    texto("[1][2][3] Escena    [Espacio] Pausar/continuar    [R] Reiniciar y pausar    [N] +0.25 s en pausa    [E] Easing (2 y 3)",
          18, y + 12, 20, COLOR_TEXTO, ANCHO - 36);
    texto("Cámara:  [Izq/Der] Girar    [Arriba/Abajo] Acercar/alejar    [W/S] Altura    [C] Restablecer          [ESC] Salir",
          18, y + 42, 20, COLOR_SUAVETEXT, ANCHO - 36);
}

// =============================================================================
// 7. PRUEBAS MATEMÁTICAS  (no abren ventana)
// =============================================================================
struct Marcador { int total = 0; int fallas = 0; };

void comprobar(Marcador &m, const char *nombre, float obtenido, float esperado, float tol = 1e-4f)
{
    m.total++;
    bool ok = fabsf(obtenido - esperado) <= tol;      // false también si es NaN
    if (!ok) m.fallas++;
    printf("[%s] %-52s obtenido=%10.5f esperado=%10.5f\n",
           ok ? " OK " : "FALLA", nombre, obtenido, esperado);
}

void verificar(Marcador &m, const char *nombre, bool condicion)
{
    m.total++;
    if (!condicion) m.fallas++;
    printf("[%s] %s\n", condicion ? " OK " : "FALLA", nombre);
}

void comprobarPunto(Marcador &m, const char *nombre, Vector3 p, Vector3 q, float tol = 1e-4f)
{
    char rotulo[128];
    snprintf(rotulo, sizeof(rotulo), "%s (dist.)", nombre);
    comprobar(m, rotulo, distancia(p, q), 0.0f, tol);
}

typedef Vector3 (*Trayectoria)(float);

Vector3 enTiempo(Trayectoria f, float t, bool suavizado)
{
    return f(parametro(progresoCiclo(t, PERIODO), suavizado));
}

// Continuidad: paso máximo entre muestras y cierre de varios ciclos
void probarContinuidad(Marcador &m, const char *nombre, Trayectoria f, bool suavizado)
{
    const float dt = 0.001f;
    float pasoMax = 0.0f;
    for (int i = 0; i < 12000; i++) {                 // 3 ciclos
        float paso = distancia(enTiempo(f, i * dt, suavizado), enTiempo(f, (i + 1) * dt, suavizado));
        pasoMax = fmaxf(pasoMax, paso);
    }
    verificar(m, TextFormat("%s: sin saltos (paso max = %.4f u)", nombre, pasoMax), pasoMax < 0.02f);
    for (int k = 1; k <= 3; k++)
        comprobarPunto(m, TextFormat("%s: cierre del ciclo %d", nombre, k),
                       enTiempo(f, k * PERIODO - 0.00001f, suavizado),
                       enTiempo(f, k * PERIODO, suavizado), 0.001f);
}

int ejecutarPruebas()
{
    Marcador m;
    printf("=== Normalizacion con fmodf ===\n");
    const float tiempos[]   = { 0.0f, 1.0f, 2.0f, 3.0f, 4.0f, 9.0f, 3.999f, -1.0f };
    const float esperados[] = { 0.0f, 0.25f, 0.5f, 0.75f, 0.0f, 0.25f, 0.99975f, 0.75f };
    for (int i = 0; i < 8; i++)
        comprobar(m, TextFormat("u(t = %.3f)", tiempos[i]), progresoCiclo(tiempos[i], PERIODO), esperados[i]);
    comprobar(m, "u con periodo cero (sin division)", progresoCiclo(1.0f, 0.0f), 0.0f);

    printf("\n=== Smoothstep ===\n");
    const float us[] = { 0.0f, 0.25f, 0.5f, 0.75f, 1.0f };
    const float ss[] = { 0.0f, 0.15625f, 0.5f, 0.84375f, 1.0f };
    for (int i = 0; i < 5; i++)
        comprobar(m, TextFormat("smoothstep(%.2f)", us[i]), smoothstep(us[i]), ss[i]);
    comprobar(m, "derivada en u = 0",   derivadaSmoothstep(0.0f), 0.0f);
    comprobar(m, "derivada en u = 0.5", derivadaSmoothstep(0.5f), 1.5f);
    comprobar(m, "derivada en u = 1",   derivadaSmoothstep(1.0f), 0.0f);

    printf("\n=== Carriles lineales ===\n");
    Vector3 a1 = puntoCarril(P0, CARRIL_UNIFORME), b1 = puntoCarril(P1, CARRIL_UNIFORME);
    Vector3 a2 = puntoCarril(P0, CARRIL_SUAVE),    b2 = puntoCarril(P1, CARRIL_SUAVE);
    comprobar(m, "longitud de referencia",  distancia(P0, P1), 10.198f, 0.001f);
    comprobar(m, "longitud carril uniforme", distancia(a1, b1), distancia(P0, P1));
    comprobar(m, "longitud carril suave",    distancia(a2, b2), distancia(P0, P1));
    comprobarPunto(m, "mismo vector de desplazamiento",
                   { b1.x - a1.x, b1.y - a1.y, b1.z - a1.z },
                   { b2.x - a2.x, b2.y - a2.y, b2.z - a2.z });
    comprobar(m, "separacion entre carriles", distancia(a1, a2), 2.5f);
    comprobar(m, "separacion perpendicular al recorrido",
              (a1.x - a2.x) * (P1.x - P0.x) + (a1.y - a2.y) * (P1.y - P0.y)
              + (a1.z - a2.z) * (P1.z - P0.z), 0.0f);

    printf("\n=== Movimiento lineal ===\n");
    comprobarPunto(m, "t=0 en P0", posLineal(P0, P1, progresoCiclo(0.0f, PERIODO)), P0);
    comprobarPunto(m, "t=1 uniforme", posLineal(P0, P1, progresoCiclo(1.0f, PERIODO)), { -2.0f, 1.5f, -1.5f });
    comprobarPunto(m, "t=1 suave", posLineal(P0, P1, smoothstep(progresoCiclo(1.0f, PERIODO))),
                   { -2.75f, 1.3125f, -2.0625f });
    comprobarPunto(m, "t=2 punto medio", posLineal(P0, P1, progresoCiclo(2.0f, PERIODO)), { 0.0f, 2.0f, 0.0f });
    comprobarPunto(m, "t=4 reinicio en P0", posLineal(P0, P1, progresoCiclo(4.0f, PERIODO)), P0);
    verificar(m, "salto esperado en el reinicio (discontinuidad)",
              distancia(posLineal(P0, P1, progresoCiclo(3.999f, PERIODO)),
                        posLineal(P0, P1, progresoCiclo(4.0f, PERIODO))) > 10.0f);
    comprobar(m, "rapidez uniforme", rapidezLineal(0.3f, false), 2.550f, 0.001f);
    comprobar(m, "rapidez maxima suavizada", rapidezLineal(0.5f, true), 3.824f, 0.001f);
    comprobar(m, "rapidez numerica uniforme",
              distancia(posLineal(P0, P1, progresoCiclo(1.0f, PERIODO)),
                        posLineal(P0, P1, progresoCiclo(1.01f, PERIODO))) / 0.01f, 2.550f, 0.002f);

    printf("\n=== Frecuencias ===\n");
    comprobar(m, "frecuencia [Hz]", FRECUENCIA, 0.25f);
    comprobar(m, "frecuencia angular [rad/s]", OMEGA, 1.571f, 0.001f);

    printf("\n=== Movimiento oscilatorio ===\n");
    const float xs[] = { 0.0f, 4.0f, 0.0f, -4.0f, 0.0f };
    for (int i = 0; i < 5; i++)
        comprobar(m, TextFormat("x(t = %d)", i), enTiempo(posOscilatoria, (float)i, false).x, xs[i]);
    float xMax = 0.0f;
    for (int i = 0; i <= 8000; i++) {
        xMax = fmaxf(xMax, fabsf(enTiempo(posOscilatoria, i * 0.001f, false).x));
        xMax = fmaxf(xMax, fabsf(enTiempo(posOscilatoria, i * 0.001f, true).x));
    }
    comprobar(m, "limite |x| <= A (original y suave)", xMax, AMPLITUD);
    comprobar(m, "rapidez maxima", rapidezOscilatoria(0.0f, false), 6.283f, 0.001f);
    comprobar(m, "aceleracion maxima", fabsf(aceleracionMAS(AMPLITUD)), 9.870f, 0.001f);
    comprobar(m, "rapidez numerica en equilibrio",
              (enTiempo(posOscilatoria, 0.01f, false).x - enTiempo(posOscilatoria, 0.0f, false).x) / 0.01f,
              6.283f, 0.002f);
    comprobar(m, "aceleracion numerica en +A",
              (enTiempo(posOscilatoria, 1.05f, false).x - 2.0f * enTiempo(posOscilatoria, 1.0f, false).x
               + enTiempo(posOscilatoria, 0.95f, false).x) / (0.05f * 0.05f), -9.870f, 0.02f);

    printf("\n=== Movimiento orbital ===\n");
    comprobarPunto(m, "t=0", enTiempo(posOrbital, 0.0f, false), {  4.5f, 1.0f,  0.0f });
    comprobarPunto(m, "t=1", enTiempo(posOrbital, 1.0f, false), {  0.0f, 1.0f,  4.5f });
    comprobarPunto(m, "t=2", enTiempo(posOrbital, 2.0f, false), { -4.5f, 1.0f,  0.0f });
    comprobarPunto(m, "t=3", enTiempo(posOrbital, 3.0f, false), {  0.0f, 1.0f, -4.5f });
    comprobarPunto(m, "periodicidad t=1.3 y t=9.3",
                   enTiempo(posOrbital, 1.3f, false), enTiempo(posOrbital, 9.3f, false));
    float errorRadio = 0.0f;
    for (int i = 0; i <= 8000; i++) {
        for (int k = 0; k < 2; k++) {
            Vector3 p = enTiempo(posOrbital, i * 0.001f, k == 1);
            errorRadio = fmaxf(errorRadio, fabsf(sqrtf(p.x * p.x + p.z * p.z) - RADIO));
        }
    }
    comprobar(m, "error maximo de radio (original y suave)", errorRadio, 0.0f);
    comprobar(m, "rapidez uniforme", rapidezOrbital(0.3f, false), 7.069f, 0.001f);
    comprobar(m, "aceleracion centripeta", aceleracionCentripeta(), 11.103f, 0.001f);
    comprobar(m, "rapidez numerica",
              distancia(enTiempo(posOrbital, 1.0f, false), enTiempo(posOrbital, 1.01f, false)) / 0.01f,
              7.069f, 0.002f);

    printf("\n=== Variantes con easing ===\n");
    comprobar(m, "oscilatorio suave t=1", enTiempo(posOscilatoria, 1.0f, true).x, 3.32588f);
    comprobarPunto(m, "orbital suave t=1", enTiempo(posOrbital, 1.0f, true), { 2.50007f, 1.0f, 3.74161f });
    comprobarPunto(m, "oscilatorio coincide en t=2",
                   enTiempo(posOscilatoria, 2.0f, true), enTiempo(posOscilatoria, 2.0f, false));
    comprobarPunto(m, "orbital coincide en t=2",
                   enTiempo(posOrbital, 2.0f, true), enTiempo(posOrbital, 2.0f, false));
    comprobar(m, "rapidez suave nula al iniciar ciclo", rapidezOrbital(0.0f, true), 0.0f);
    comprobar(m, "rapidez suave orbital maxima", rapidezOrbital(0.5f, true), 1.5f * 7.069f, 0.002f);

    printf("\n=== Continuidad de trayectorias periodicas ===\n");
    probarContinuidad(m, "oscilatorio", posOscilatoria, false);
    probarContinuidad(m, "oscilatorio suave", posOscilatoria, true);
    probarContinuidad(m, "orbital", posOrbital, false);
    probarContinuidad(m, "orbital suave", posOrbital, true);

    printf("\n=== Controles de la simulacion ===\n");
    Estado e;
    Entrada nada, paso, reiniciar, pausar, easing, escena2;
    paso.paso = true; reiniciar.reiniciar = true; pausar.pausar = true;
    easing.easing = true; escena2.escena = 2;
    actualizarEstado(e, paso, 0.5f);
    comprobar(m, "N se ignora en marcha (solo avanza dt)", (float)e.tiempo, 0.5f);
    actualizarEstado(e, reiniciar, 0.016f);
    verificar(m, "R deja t = 0 exacto y en pausa", e.tiempo == 0.0 && e.pausa);
    actualizarEstado(e, nada, 0.016f);
    verificar(m, "en pausa el tiempo no avanza", e.tiempo == 0.0);
    actualizarEstado(e, paso, 0.016f);
    comprobar(m, "N avanza 0.25 s en pausa", (float)e.tiempo, 0.25f);
    actualizarEstado(e, pausar, 0.25f);
    verificar(m, "Espacio continua", !e.pausa && e.tiempo > 0.25);
    actualizarEstado(e, easing, 0.0f);
    verificar(m, "E no actua en la escena lineal", !e.easing);
    actualizarEstado(e, escena2, 0.016f);
    verificar(m, "cambiar de escena muestra t=0 aun en marcha", e.escena == 2 && e.tiempo == 0.0 && !e.pausa);
    actualizarEstado(e, nada, 0.016f);
    comprobar(m, "el tiempo avanza en el siguiente fotograma", (float)e.tiempo, 0.016f);
    actualizarEstado(e, easing, 0.0f);
    verificar(m, "E activa el easing en la escena 2", e.easing);

    printf("\nRESULTADO: %d pruebas, %d fallas\n", m.total, m.fallas);
    return (m.fallas == 0) ? 0 : 1;
}

// =============================================================================
// 8. PROGRAMA PRINCIPAL
// =============================================================================
int main(int argc, char **argv)
{
    if (argc > 1) {
        if (strcmp(argv[1], "--pruebas") == 0) return ejecutarPruebas();
        printf("Uso: cinematica.exe [--pruebas]\n");
        return 2;
    }

    InitWindow(ANCHO, ALTO, "Laboratorio de Cinematica 3D");
    if (!IsWindowReady()) {
        printf("ERROR: no se pudo crear la ventana.\n");
        return 1;
    }
    SetTargetFPS(60);

    // La escena 3D se dibuja en su propia textura para no quedar bajo el texto
    RenderTexture2D vista = LoadRenderTexture(VISTA_W, VISTA_H);
    if (!IsRenderTextureValid(vista)) {
        printf("ERROR: no se pudo crear la vista 3D.\n");
        CloseWindow();
        return 1;
    }

    Estado estado;
    CamaraOrbital orbita;

    while (!WindowShouldClose())              // ESC o botón de cerrar
    {
        float dt = GetFrameTime();            // Independiente de los FPS
        actualizarEstado(estado, leerEntrada(), dt);
        controlarCamara(orbita, dt);
        Camera3D cam = construirCamara(orbita);
        float t = (float)estado.tiempo;

        BeginTextureMode(vista);
            ClearBackground(COLOR_FONDO);
            BeginMode3D(cam);
                DrawGrid(14, 1.0f);
                if (estado.escena == 1)      escenaLineal(t);
                else if (estado.escena == 2) escenaOscilatoria(t, estado.easing);
                else                         escenaOrbital(t, estado.easing);
            EndMode3D();
        EndTextureMode();

        BeginDrawing();
            ClearBackground(COLOR_FONDO);
            // Las texturas de render quedan invertidas en Y: alto negativo
            DrawTextureRec(vista.texture, { 0.0f, 0.0f, (float)VISTA_W, -(float)VISTA_H },
                           { 0.0f, (float)CABECERA }, WHITE);
            BeginScissorMode(0, CABECERA, VISTA_W, VISTA_H);
                etiquetasEscena(estado, cam);
            EndScissorMode();
            dibujarInterfaz(estado);
        EndDrawing();
    }

    UnloadRenderTexture(vista);
    CloseWindow();
    return 0;
}
