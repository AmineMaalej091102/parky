// main.cpp - PARKY entry point. Owns the AppContext (repository + services)
// and hands control to the GTK UI shell.
#include "ui.hpp"

#include <cstdio>

int main(int argc, char **argv)
{
    AppContext ctx;

    if (ctx.repo.init() != 0) {
        std::fprintf(stderr, "Storage initialization failed.\n");
        return 1;
    }

    return ui_run(ctx, argc, argv);
}