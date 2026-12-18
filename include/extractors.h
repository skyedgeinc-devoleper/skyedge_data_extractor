#ifndef SKYEDGE_EXTRACTORS_H
#define SKYEDGE_EXTRACTORS_H
#include <stddef.h>
typedef void (*SELog)(void *ctx, const char *message);
int se_multiext(const char *input,const char *out,SELog log,void *ctx);
int se_multiext_v2(const char *input,const char *out,SELog log,void *ctx);
int se_abl(const char *input,const char *out,SELog log,void *ctx);
int se_boot(const char *input,const char *out,SELog log,void *ctx);
int se_recovery(const char *input,const char *out,SELog log,void *ctx);
int se_scan(const char *input,const char *out,SELog log,void *ctx);
#endif
