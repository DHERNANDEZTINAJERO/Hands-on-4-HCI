#include "raylib.h"
#include "rlgl.h"

int main()
{
    // ---------------------------------
    // 1. CONFIGURACION DE LA VENTANA
    // ---------------------------------

    const int ancho = 1000;
    const int alto = 650;

    InitWindow(ancho, alto, "Tutorial 1 - Transformaciones 3D");

    SetTargetFPS(60);

    // ---------------------------------
    // 2. CONFIGURACION DE LA CAMARA
    // ---------------------------------

    Camera3D camara = { 0 };

    camara.position = { 9.0f, 8.0f, 12.0f };
    camara.target = { 0.0f, 1.0f, 0.0f };
    camara.up = { 0.0f, 1.0f, 0.0f };
    camara.fovy = 45.0f;
    camara.projection = CAMERA_PERSPECTIVE;

    // ---------------------------------
    // 3. VARIABLES DE TRANSFORMACION
    // ---------------------------------

    float desplazamientoX = 0.0f;

    float angulo = 0.0f;

    float escala = 1.0f;

    // ---------------------------------
    // 4. BUCLE PRINCIPAL
    // ---------------------------------

    while (!WindowShouldClose())
    {
        float dt = GetFrameTime();

        // Movimiento del cubo de traslacion
        if (IsKeyDown(KEY_RIGHT))
        {
            desplazamientoX += 2.0f * dt;
        }

        if (IsKeyDown(KEY_LEFT))
        {
            desplazamientoX -= 2.0f * dt;
        }

        // Limitar el desplazamiento
        if (desplazamientoX > 3.0f)
        {
            desplazamientoX = 3.0f;
        }

        if (desplazamientoX < -3.0f)
        {
            desplazamientoX = -3.0f;
        }

        // Rotacion automatica
        angulo += 60.0f * dt;

        // Control del escalamiento
        if (IsKeyDown(KEY_E))
        {
            escala += 0.8f * dt;
        }

        if (IsKeyDown(KEY_Q))
        {
            escala -= 0.8f * dt;
        }

        // Limites de escala
        if (escala > 2.0f)
        {
            escala = 2.0f;
        }

        if (escala < 0.4f)
        {
            escala = 0.4f;
        }

        // Actualizar camara
        UpdateCamera(&camara, CAMERA_FREE);

        // ---------------------------------
        // 5. DIBUJAR ESCENA
        // ---------------------------------

        BeginDrawing();

        ClearBackground(RAYWHITE);

        BeginMode3D(camara);

        DrawGrid(20, 1.0f);

        // =================================
        // TRANSFORMACION 1: TRASLACION
        // =================================

        rlPushMatrix();

        rlTranslatef(-4.0f + desplazamientoX, 1.0f, 0.0f);

        DrawCube(
            {0.0f, 0.0f, 0.0f},
            1.5f, 1.5f, 1.5f,
            RED
        );

        DrawCubeWires(
            {0.0f, 0.0f, 0.0f},
            1.5f, 1.5f, 1.5f,
            MAROON
        );

        rlPopMatrix();

        // =================================
        // TRANSFORMACION 2: ROTACION
        // =================================

        rlPushMatrix();

        rlTranslatef(0.0f, 1.0f, 0.0f);

        rlRotatef(angulo, 0.0f, 1.0f, 0.0f);

        DrawCube(
            {0.0f, 0.0f, 0.0f},
            1.8f, 1.8f, 1.8f,
            BLUE
        );

        DrawCubeWires(
            {0.0f, 0.0f, 0.0f},
            1.8f, 1.8f, 1.8f,
            DARKBLUE
        );

        rlPopMatrix();

        // =================================
        // TRANSFORMACION 3: ESCALAMIENTO
        // =================================

        rlPushMatrix();

        rlTranslatef(4.0f, 1.0f, 0.0f);

        rlScalef(escala, 1.0f, escala);

        DrawSphere(
            {0.0f, 0.0f, 0.0f},
            0.8f,
            GREEN
        );

        DrawSphereWires(
            {0.0f, 0.0f, 0.0f},
            0.8f,
            12, 12,
            DARKGREEN
        );

        rlPopMatrix();

        EndMode3D();

        // ---------------------------------
        // 6. INFORMACION EN PANTALLA
        // ---------------------------------

        DrawText(
            "TUTORIAL 1: TRANSFORMACIONES 3D",
            20, 15, 24, DARKBLUE
        );

        DrawText(
            "ROJO: Traslacion (Flechas izquierda/derecha)",
            20, 60, 18, RED
        );

        DrawText(
            "AZUL: Rotacion automatica",
            20, 90, 18, BLUE
        );

        DrawText(
            "VERDE: Escalamiento (Q disminuir / E aumentar)",
            20, 120, 18, DARKGREEN
        );

        DrawText(
            "Camara: Mouse y WASD",
            20, 155, 18, DARKGRAY
        );

        EndDrawing();
    }

    // ---------------------------------
    // 7. CERRAR PROGRAMA
    // ---------------------------------

    CloseWindow();

    return 0;
}
