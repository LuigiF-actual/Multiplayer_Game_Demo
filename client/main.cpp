
#include <iostream>

#include "raylib.h"

#include "Includes/Player.hpp"


int main()
{
    InitWindow(720, 720, "Client");

    Player plr{0};

	std::cout << "Hello From client\n";

    while (!WindowShouldClose())
    {
        BeginDrawing();
        ClearBackground(WHITE);
        plr.Update();
        EndDrawing();
    }

    CloseWindow();

}