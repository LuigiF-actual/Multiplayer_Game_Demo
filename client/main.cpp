
#include <iostream>

#include "raylib.h"


int main()
{
    InitWindow(720, 720, "Client");

	std::cout << "Hello From client\n";

    while (!WindowShouldClose())
    {
        BeginDrawing();
        EndDrawing();
    }

    CloseWindow();

}