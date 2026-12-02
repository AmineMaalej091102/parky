// main.cpp - PARKY entry point. Owns the AppContext (repository + services)
// and drives the GTK 4 application lifecycle.
#include "ui.hpp"
#include "ui_internal.hpp"

#include <cstdio>

namespace {

struct ActivateData {
    AppContext *ctx;
    GtkApplication *app;
};

void on_activate(GtkApplication *app, gpointer user_data) {
    auto *data = static_cast<ActivateData *>(user_data);
    ui_on_activate(app, data->ctx);
}

} // namespace

int main(int argc, char **argv) {
    AppContext ctx;

    if (ctx.repo.init() != 0) {
        std::fprintf(stderr, "Storage initialization failed.\n");
        return 1;
    }

    GtkApplication *app =
        gtk_application_new("tn.parky.desktop", G_APPLICATION_FLAGS_NONE);
    ActivateData data{&ctx, app};
    g_signal_connect(app, "activate", G_CALLBACK(on_activate), &data);

    const int status = g_application_run(G_APPLICATION(app), argc, argv);
    g_object_unref(app);
    ctx.repo.cleanup();
    return status;
}