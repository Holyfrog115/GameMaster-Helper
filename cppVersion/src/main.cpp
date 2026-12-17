#include "app/cli.hpp"
#include "app/gamesession.hpp"
#if defined(_WIN32) || defined(_WIN64)
#include <Windows.h>
#endif

int main()
{
#if defined(_WIN32) || defined(_WIN64)
    SetConsoleCP(65001);
    SetConsoleOutputCP(65001);
#endif

    GameSession session;
    CLI cli{session};
    cli.Run();

    return 0;
}