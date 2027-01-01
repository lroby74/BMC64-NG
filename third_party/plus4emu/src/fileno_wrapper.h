#ifndef FILENO_WRAPPER
#define FILENO_WRAPPER

#ifdef __cplusplus
extern "C" {
#endif

int plus4_fileno(FILE* fp);
int plus4_fsync(FILE* fp);

#ifdef __cplusplus
}
#endif

#endif
