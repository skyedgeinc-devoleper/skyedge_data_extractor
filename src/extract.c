#include "app.h"
#include "extractors.h"
#include <archive.h>
#include <archive_entry.h>
#include <zlib.h>
#include <stdio.h>
#include <stdarg.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#include <sys/stat.h>
#include <limits.h>

static uint32_t rd32(const unsigned char *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static uint32_t align_page(uint32_t n,uint32_t page){return page ? ((n+page-1)/page)*page : n;}
static int read_header(const char *path,unsigned char *buf,size_t cap,size_t *got){
    FILE *f=fopen(path,"rb"); if(!f)return 0; *got=fread(buf,1,cap,f); fclose(f); return 1;
}
void app_log(App *app,const char *fmt,...){
    va_list ap; va_start(ap,fmt); char *s=g_strdup_vprintf(fmt,ap); va_end(ap);
    GtkTextBuffer *b=gtk_text_view_get_buffer(GTK_TEXT_VIEW(app->log)); GtkTextIter e;
    gtk_text_buffer_get_end_iter(b,&e); gtk_text_buffer_insert(b,&e,s,-1); gtk_text_buffer_insert(b,&e,"\n",1); g_free(s);
}
void app_choose_input(GtkButton *b,gpointer p){
    (void)b; App *a=p; GtkWidget*d=gtk_file_chooser_dialog_new("Choose input",GTK_WINDOW(a->window),GTK_FILE_CHOOSER_ACTION_OPEN,"Cancel",GTK_RESPONSE_CANCEL,"Open",GTK_RESPONSE_ACCEPT,NULL);
    if(gtk_dialog_run(GTK_DIALOG(d))==GTK_RESPONSE_ACCEPT){char*x=gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(d));gtk_entry_set_text(GTK_ENTRY(a->input),x);g_free(x);}gtk_widget_destroy(d);
}
void app_choose_output(GtkButton *b,gpointer p){
    (void)b; App *a=p; GtkWidget*d=gtk_file_chooser_dialog_new("Choose output folder",GTK_WINDOW(a->window),GTK_FILE_CHOOSER_ACTION_SELECT_FOLDER,"Cancel",GTK_RESPONSE_CANCEL,"Select",GTK_RESPONSE_ACCEPT,NULL);
    if(gtk_dialog_run(GTK_DIALOG(d))==GTK_RESPONSE_ACCEPT){char*x=gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(d));gtk_entry_set_text(GTK_ENTRY(a->output),x);g_free(x);}gtk_widget_destroy(d);
}
static int is_boot(const unsigned char*h,size_t n){return n>=8 && !memcmp(h,"ANDROID!",8);}
void app_inspect(App *a){
    const char *p=gtk_entry_get_text(GTK_ENTRY(a->input)); unsigned char h[4096];size_t n=0;
    if(!*p){app_log(a,"ERROR: choose an input file.");return;}
    if(!read_header(p,h,sizeof(h),&n)){app_log(a,"ERROR: cannot read %s",p);return;}
    app_log(a,"Inspect: %s",p);
    if(is_boot(h,n)){
        uint32_t k=rd32(h+8),r=rd32(h+16),s=rd32(h+24),page=rd32(h+36),ver=rd32(h+40);
        if(page<512||page>65536||(page&(page-1)))page=2048;
        app_log(a,"Android boot image detected.");
        app_log(a,"Header version field (legacy location): %u; page size: %u; kernel: %u bytes; ramdisk: %u bytes; second: %u bytes.",ver,page,k,r,s);
        if(n>=44) app_log(a,"Legacy component offsets are calculated during extraction; validate against the device's boot image header specification.");
    } else if(n>=4&&!memcmp(h,"PK\003\004",4)) app_log(a,"ZIP archive detected.");
    else if(n>=2&&h[0]==0x1f&&h[1]==0x8b) app_log(a,"GZIP stream detected.");
    else if(n>=6&&(!memcmp(h,"070701",6)||!memcmp(h,"070702",6))) app_log(a,"CPIO newc/crc archive detected.");
    else if(n>=4&&!memcmp(h,"hsqs",4)) app_log(a,"SquashFS filesystem detected (recognition only).");
    else if(n>=4&&!memcmp(h,"cram",4)) app_log(a,"Possible CramFS filesystem detected.");
    else if(n>=4&&!memcmp(h,"\x7f""ELF",4)) app_log(a,"ELF executable/object detected (machine code, not necessarily an archive).");
    else if(n>=2&&h[0]=='M'&&h[1]=='Z') app_log(a,"MZ/PE executable detected (machine code or DOS stub).");
    else if(n>=4&&(!memcmp(h,"\xfe\xed\xfa\xce",4)||!memcmp(h,"\xce\xfa\xed\xfe",4)||!memcmp(h,"\xfe\xed\xfa\xcf",4)||!memcmp(h,"\xcf\xfa\xed\xfe",4)||!memcmp(h,"\xca\xfe\xba\xbe",4))) app_log(a,"Mach-O executable/object detected (machine code).");
    else if(n>=6&&(!memcmp(h,"GIF87a",6)||!memcmp(h,"GIF89a",6))) app_log(a,"GIF image detected.");
    else if(n>=8&&!memcmp(h,"\x89PNG\r\n\x1a\n",8)) app_log(a,"PNG image detected.");
    else if(n>=5&&!memcmp(h,"%PDF-",5)) app_log(a,"PDF document detected.");
    else if(n>=6&&!memcmp(h,"7z\xbc\xaf\x27\x1c",6)) app_log(a,"7-Zip archive detected.");
    else app_log(a,"Unknown format. No recognized header signature; this does not prove the file is empty.");
}
static int safe_relative(const char *n){
    if(!n||!*n||n[0]=='/'||n[0]=='\\'||strchr(n,':'))return 0;
    const char *p=n; while(*p){while(*p=='/'||*p=='\\')p++; if(p[0]=='.'&&p[1]=='.'&&(p[2]=='/'||p[2]=='\\'||p[2]==0))return 0; while(*p&&*p!='/'&&*p!='\\')p++;}
    return 1;
}
static int extract_archive_file(App*a,const char*src,const char*dest){
    struct archive *ar=archive_read_new(); archive_read_support_filter_all(ar); archive_read_support_format_all(ar);
    if(archive_read_open_filename(ar,src,10240)!=ARCHIVE_OK){app_log(a,"Archive open failed: %s",archive_error_string(ar));archive_read_free(ar);return 0;}
    struct archive *dw=archive_write_disk_new();
    archive_write_disk_set_options(dw,ARCHIVE_EXTRACT_TIME|ARCHIVE_EXTRACT_PERM|ARCHIVE_EXTRACT_SECURE_NODOTDOT|ARCHIVE_EXTRACT_SECURE_SYMLINKS);
    archive_write_disk_set_standard_lookup(dw);
    struct archive_entry *e; int count=0,rc;
    while((rc=archive_read_next_header(ar,&e))==ARCHIVE_OK){
        const char*n=archive_entry_pathname(e);
        if(!safe_relative(n)){app_log(a,"Skipped unsafe path: %s",n?n:"(null)");archive_read_data_skip(ar);continue;}
        char *full=g_build_filename(dest,n,NULL);archive_entry_set_pathname(e,full);g_free(full);
        rc=archive_write_header(dw,e);
        if(rc==ARCHIVE_OK||rc==ARCHIVE_WARN){
            const void*buf;size_t sz;la_int64_t off;
            while((rc=archive_read_data_block(ar,&buf,&sz,&off))==ARCHIVE_OK)
                if(archive_write_data_block(dw,buf,sz,off)<ARCHIVE_OK){app_log(a,"Write error: %s",archive_error_string(dw));break;}
            archive_write_finish_entry(dw);count++;
        }else{app_log(a,"Entry skipped: %s",archive_error_string(dw));archive_read_data_skip(ar);}
    }
    app_log(a,"Archive extraction complete. Entries written: %d.",count);
    archive_write_close(dw);archive_write_free(dw);archive_read_close(ar);archive_read_free(ar);return count;
}
static int copy_range(FILE*in,const char*out,uint64_t off,uint64_t len){
    if(fseek(in,(long)off,SEEK_SET)!=0)return 0; FILE*f=fopen(out,"wb");if(!f)return 0;
    unsigned char buf[65536];uint64_t left=len;int ok=1;
    while(left){size_t want=left>sizeof(buf)?sizeof(buf):(size_t)left;size_t got=fread(buf,1,want,in);if(!got||fwrite(buf,1,got,f)!=got){ok=0;break;}left-=got;}
    fclose(f);return ok;
}
static int extract_android_boot(App*a,const char*src,const char*dest){
    unsigned char h[4096];size_t n=0;if(!read_header(src,h,sizeof(h),&n)||!is_boot(h,n))return 0;
    FILE*f=fopen(src,"rb");if(!f)return 0;
    uint32_t kernel=rd32(h+8),ramdisk=rd32(h+16),second=rd32(h+24),page=rd32(h+36),ver=rd32(h+40);
    if(page<512||page>65536||(page&(page-1)))page=2048;
    if(ver>2) { /* v3/v4 use a 4096-byte header and different field offsets */ page=4096; kernel=rd32(h+8); ramdisk=rd32(h+12); second=0; }
    uint64_t off=page;
    char *kp=g_build_filename(dest,"kernel",NULL),*rp=g_build_filename(dest,"ramdisk",NULL),*sp=g_build_filename(dest,"second",NULL);
    int ok=1;
    if(kernel){ok &= copy_range(f,kp,off,kernel);off+=align_page(kernel,page);}
    if(ramdisk){ok &= copy_range(f,rp,off,ramdisk);off+=align_page(ramdisk,page);}
    if(second){ok &= copy_range(f,sp,off,second);}
    fclose(f);
    app_log(a,ok?"Android boot components extracted (kernel/ramdisk/second where present).":"Android boot extraction failed; image may be truncated or unsupported.");
    app_log(a,"NOTE: vendor_boot, DTB, signatures and all newer header variants are not fully handled by this basic parser.");
    g_free(kp);g_free(rp);g_free(sp);return ok;
}
static void extractor_log(void *ctx,const char *message);
void app_extract(App*a){
    const char*src=gtk_entry_get_text(GTK_ENTRY(a->input));const char*dest=gtk_entry_get_text(GTK_ENTRY(a->output));
    if(!*src||!*dest){app_log(a,"ERROR: select input and output directory.");return;}
    struct stat st;if(stat(dest,&st)!=0||!S_ISDIR(st.st_mode)){app_log(a,"ERROR: output directory does not exist.");return;}
    unsigned char h[64];size_t n=0;if(!read_header(src,h,sizeof(h),&n)){app_log(a,"ERROR: cannot read input.");return;}
    if(is_boot(h,n)){if(!extract_android_boot(a,src,dest))app_log(a,"Android boot extraction did not complete.");return;}
    app_log(a,"Starting general archive extraction...");
    if(!extract_archive_file(a,src,dest)){app_log(a,"No standard archive entries extracted; starting universal binary scan...");se_scan(src,dest,extractor_log,a);}
}

static void extractor_log(void *ctx,const char *message){App *a=(App*)ctx;app_log(a,"%s",message);}
void app_run_selected(App *a){
    const char *src=gtk_entry_get_text(GTK_ENTRY(a->input));
    const char *dest=gtk_entry_get_text(GTK_ENTRY(a->output));
    int mode=gtk_combo_box_get_active(GTK_COMBO_BOX(a->extractor));
    if(!*src||!*dest){app_log(a,"ERROR: select input and output directory.");return;}
    struct stat st;if(stat(dest,&st)!=0||!S_ISDIR(st.st_mode)){app_log(a,"ERROR: output directory does not exist.");return;}
    app_log(a,"Starting selected extractor module...");
    int ok=0;
    switch(mode){
      case 1: ok=se_multiext(src,dest,extractor_log,a);break;
      case 2: ok=se_multiext_v2(src,dest,extractor_log,a);break;
      case 3: ok=se_abl(src,dest,extractor_log,a);break;
      case 4: ok=se_boot(src,dest,extractor_log,a);break;
      case 5: ok=se_recovery(src,dest,extractor_log,a);break;
      case 6: ok=se_scan(src,dest,extractor_log,a);break;
      default: app_extract(a);return;
    }
    app_log(a,ok?"Selected extractor finished.":"Selected extractor did not complete. Check log and external dependencies.");
}
