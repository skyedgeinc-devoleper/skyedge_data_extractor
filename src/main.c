#define APP_TITLE "SkyEdge Data Extractor"
#define APP_VERSION "27.1E Beta 2"
#include "app.h"
#include "extractors.h"
static void on_inspect_clicked(GtkButton *b, gpointer p){(void)b; app_inspect((App*)p);}
static void on_extract_clicked(GtkButton *b, gpointer p){(void)b; app_run_selected((App*)p);}
int main(int argc, char **argv) {
    gtk_init(&argc, &argv);
    App app = {0};
    app.window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(app.window), APP_TITLE);
    gtk_window_set_default_size(GTK_WINDOW(app.window), 820, 600);
    gtk_container_set_border_width(GTK_CONTAINER(app.window), 14);
    g_signal_connect(app.window, "destroy", G_CALLBACK(gtk_main_quit), NULL);

    GtkWidget *root = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_add(GTK_CONTAINER(app.window), root);
    GtkWidget *heading = gtk_label_new(NULL);
    char *markup = g_strdup_printf("<span size='large' weight='bold'>%s</span>  <span foreground='#777'>%s</span>", APP_TITLE, APP_VERSION);
    gtk_label_set_markup(GTK_LABEL(heading), markup); g_free(markup);
    gtk_widget_set_halign(heading, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(root), heading, FALSE, FALSE, 0);

    app.input = gtk_entry_new(); app.output = gtk_entry_new();
    GtkWidget *inrow = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    GtkWidget *outrow = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    GtkWidget *inlabel = gtk_label_new("Input file (any format)");
    GtkWidget *outlabel = gtk_label_new("Output directory");
    gtk_widget_set_size_request(inlabel, 145, -1); gtk_widget_set_size_request(outlabel,145,-1);
    GtkWidget *ib = gtk_button_new_with_label("Browse…");
    GtkWidget *ob = gtk_button_new_with_label("Browse…");
    g_signal_connect(ib,"clicked",G_CALLBACK(app_choose_input),&app);
    g_signal_connect(ob,"clicked",G_CALLBACK(app_choose_output),&app);
    gtk_box_pack_start(GTK_BOX(inrow),inlabel,FALSE,FALSE,0);
    gtk_box_pack_start(GTK_BOX(inrow),app.input,TRUE,TRUE,0);
    gtk_box_pack_start(GTK_BOX(inrow),ib,FALSE,FALSE,0);
    gtk_box_pack_start(GTK_BOX(outrow),outlabel,FALSE,FALSE,0);
    gtk_box_pack_start(GTK_BOX(outrow),app.output,TRUE,TRUE,0);
    gtk_box_pack_start(GTK_BOX(outrow),ob,FALSE,FALSE,0);
    gtk_box_pack_start(GTK_BOX(root),inrow,FALSE,FALSE,0);
    gtk_box_pack_start(GTK_BOX(root),outrow,FALSE,FALSE,0);

    GtkWidget *mode_row=gtk_box_new(GTK_ORIENTATION_HORIZONTAL,8);
    GtkWidget *mode_label=gtk_label_new("Extractor module");
    app.extractor=gtk_combo_box_text_new();
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app.extractor),"General archive / Android boot parser");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app.extractor),"multiext: JPEG carving");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app.extractor),"multiextV2: Binwalk image carving");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app.extractor),"extforabl: UEFI FV + image carving");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app.extractor),"bootext: boot component carving");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app.extractor),"recext: recovery.img extraction");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(app.extractor),"Universal scan: embedded files / binary data");
    gtk_combo_box_set_active(GTK_COMBO_BOX(app.extractor),0);
    gtk_box_pack_start(GTK_BOX(mode_row),mode_label,FALSE,FALSE,0);
    gtk_box_pack_start(GTK_BOX(mode_row),app.extractor,TRUE,TRUE,0);
    gtk_box_pack_start(GTK_BOX(root),mode_row,FALSE,FALSE,0);

    GtkWidget *actions=gtk_box_new(GTK_ORIENTATION_HORIZONTAL,8);
    GtkWidget *inspect=gtk_button_new_with_label("Inspect file");
    GtkWidget *extract=gtk_button_new_with_label("Extract");
    g_signal_connect(inspect,"clicked",G_CALLBACK(on_inspect_clicked),&app);
    g_signal_connect(extract,"clicked",G_CALLBACK(on_extract_clicked),&app);
    gtk_box_pack_start(GTK_BOX(actions),inspect,FALSE,FALSE,0);
    gtk_box_pack_start(GTK_BOX(actions),extract,FALSE,FALSE,0);
    gtk_box_pack_start(GTK_BOX(root),actions,FALSE,FALSE,0);

    GtkWidget *ll=gtk_label_new("Diagnostic and extraction log");
    gtk_widget_set_halign(ll,GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(root),ll,FALSE,FALSE,0);
    GtkWidget *scroll=gtk_scrolled_window_new(NULL,NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll),GTK_POLICY_AUTOMATIC,GTK_POLICY_AUTOMATIC);
    app.log=gtk_text_view_new(); gtk_text_view_set_editable(GTK_TEXT_VIEW(app.log),FALSE);
    gtk_text_view_set_monospace(GTK_TEXT_VIEW(app.log),TRUE);
    gtk_container_add(GTK_CONTAINER(scroll),app.log);
    gtk_box_pack_start(GTK_BOX(root),scroll,TRUE,TRUE,0);
    app.status=gtk_label_new("C / GTK 3 / libarchive / zlib");
    gtk_widget_set_halign(app.status,GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(root),app.status,FALSE,FALSE,0);
    app_log(&app,"Ready. SkyEdge Data Extractor 27.1E Beta 2. Select a file or run the universal embedded-file scanner.");
    app_log(&app,"External tools for selected modules: Binwalk, abootimg, lz4, cpio, gzip.");
    gtk_widget_show_all(app.window); gtk_main(); return 0;
}
