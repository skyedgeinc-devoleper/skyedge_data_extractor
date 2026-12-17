#ifndef SKYEDGE_APP_H
#define SKYEDGE_APP_H
#include <gtk/gtk.h>
typedef struct {
    GtkWidget *window, *input, *output, *log, *progress, *status, *extractor;
} App;
void app_log(App *app, const char *fmt, ...);
void app_inspect(App *app);
void app_extract(App *app);
void app_run_selected(App *app);
void app_choose_input(GtkButton *, gpointer);
void app_choose_output(GtkButton *, gpointer);
#endif
